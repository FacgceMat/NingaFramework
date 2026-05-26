// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatCastActor.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "NinjaCombatFunctionLibrary.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "Interfaces/Components/CombatWeaponManagerInterface.h"
#include "Net/UnrealNetwork.h"

FName ANinjaCombatCastActor::CastSphereName = "CastSphere";

ANinjaCombatCastActor::ANinjaCombatCastActor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	bReinforceHitResults = true;
	bShouldIgnoreSource = true;
	bTryToAlignWithFloor = true;
	bManageEffectRemoval = true;
	FloorHeightDistanceCheck = 1000.f;
	FloorTraceChannel = ECC_Visibility;
	FloorOffset = FVector(0.f, 0.f, 5.f);
	HitResultChannel = ECC_Visibility;
	
	CastSphere = CreateOptionalDefaultSubobject<USphereComponent>(CastSphereName);
	if (IsValid(CastSphere))
	{
		CastSphere->SetSphereRadius(60.f);
		CastSphere->SetAutoActivate(false);
		SetRootComponent(CastSphere);
	}
}

void ANinjaCombatCastActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, CastOwnerPtr);
}

void ANinjaCombatCastActor::BeginPlay()
{
	Super::BeginPlay();

	if (!Execute_IsManagedByPool(this))
	{
		// This actor is not managed by a pool. Start the cast on Begin Play.
		Execute_StartCast(this);
	}
}

void ANinjaCombatCastActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	RemoveAllEffects();
	Super::EndPlay(EndPlayReason);
}

void ANinjaCombatCastActor::OnActivation_Implementation()
{
	Super::OnActivation_Implementation();

	ResetCastState();
	Execute_StartCast(this);	
}

void ANinjaCombatCastActor::OnDeactivation_Implementation()
{
	Super::OnDeactivation_Implementation();

	if (IsValid(CastSphere))
	{
		CastSphere->OnComponentBeginOverlap.RemoveDynamic(this, &ThisClass::HandleOverlapBegin);
		CastSphere->OnComponentEndOverlap.RemoveDynamic(this, &ThisClass::HandleOverlapEnd);
		CastSphere->Deactivate();
	}

	RemoveAllEffects();
	ResetCastState();
}

AActor* ANinjaCombatCastActor::GetCastOwner_Implementation() const
{
	if (CastOwnerPtr.IsValid() && CastOwnerPtr->IsValidLowLevelFast())
	{
		return CastOwnerPtr.Get();
	}

	return nullptr;
}

void ANinjaCombatCastActor::SetCastOwner_Implementation(AActor* CastOwner)
{
	if (IsValid(CastOwner))
	{
		CastOwnerPtr = CastOwner;	
	}
}

void ANinjaCombatCastActor::SetGameplayEffectHandle_Implementation(FGameplayEffectSpecHandle& Handle)
{
	if (Handle.IsValid())
	{
		GameplayEffectHandle = Handle;
	}
}

void ANinjaCombatCastActor::StartCast_Implementation()
{
	if (!IsValid(CastSphere))
	{
		return;
	}

	TryAlignWithFloor();
		
	CastSphere->OnComponentBeginOverlap.AddUniqueDynamic(this, &ThisClass::HandleOverlapBegin);
	CastSphere->OnComponentEndOverlap.AddUniqueDynamic(this, &ThisClass::HandleOverlapEnd);
	CastSphere->Activate();

	if (HasAuthority())
	{
		const TArray<FOverlapInfo> Overlaps = CastSphere->GetOverlapInfos();
		for (const FOverlapInfo& Overlap : Overlaps)
		{
			const FHitResult& Hit = Overlap.OverlapInfo;
			AActor* OtherActor = Hit.GetActor();
			TryApplyToTarget(OtherActor);
		}
	}
}

USphereComponent* ANinjaCombatCastActor::GetCastSphere() const
{
	return CastSphere;
}

bool ANinjaCombatCastActor::ShouldManageEffectRemoval() const
{
	return bManageEffectRemoval
		&& GameplayEffectHandle.IsValid()
		&& GameplayEffectHandle.Data.IsValid()
		&& IsValid(GameplayEffectHandle.Data->Def)
		&& GameplayEffectHandle.Data->Def->DurationPolicy == EGameplayEffectDurationType::Infinite;
}

AActor* ANinjaCombatCastActor::GetWeapon(const FGameplayTagQuery& WeaponQuery) const
{
	const AActor* CastSource = Execute_GetCastOwner(this);
	if (!IsValid(CastSource) || WeaponQuery.IsEmpty())
	{
		return nullptr;
	}

	const UActorComponent* WeaponManager = UNinjaCombatFunctionLibrary::GetWeaponManagerComponent(CastSource);
	if (!UNinjaCombatFunctionLibrary::IsValidWeaponManagerComponent(WeaponManager))
	{
		return nullptr;
	}

	return ICombatWeaponManagerInterface::Execute_GetWeapon(WeaponManager, WeaponQuery);
}

void ANinjaCombatCastActor::ApplyEffectToTarget(AActor* Target)
{
	if (!HasAuthority() || !GameplayEffectHandle.IsValid() || !IsValid(Target))
	{
		return;
	}
	
	FGameplayAbilityTargetingLocationInfo LocationInfo;
	LocationInfo.LocationType = EGameplayAbilityTargetingLocationType::ActorTransform;
	LocationInfo.SourceActor = this;

	static constexpr bool bOneHandlePerActor = false;
	const TArray<TWeakObjectPtr<AActor>> Actors = { Target };
	const FGameplayAbilityTargetDataHandle TargetData = LocationInfo.MakeTargetDataHandleFromActors(Actors, bOneHandlePerActor);
	const TArray<FActiveGameplayEffectHandle> Handles = ApplyGameplayEffectToData(TargetData);

	if (ShouldManageEffectRemoval() && Handles.Num() > 0)
	{
		FAppliedEffects AppliedEffects;
		AppliedEffects.Handles = Handles;
		AppliedEffectsMap.Add(Target, AppliedEffects);
	}
}

void ANinjaCombatCastActor::ApplyEffectToHitResult(const FHitResult& Hit)
{
	if (!HasAuthority() || !GameplayEffectHandle.IsValid() || !Hit.HasValidHitObjectHandle())
	{
		return;
	}
	
	FGameplayAbilityTargetingLocationInfo LocationInfo;
	LocationInfo.LocationType = EGameplayAbilityTargetingLocationType::ActorTransform;
	LocationInfo.SourceActor = this;

	const FGameplayAbilityTargetDataHandle TargetData = LocationInfo.MakeTargetDataHandleFromHitResult(nullptr, Hit);
	const TArray<FActiveGameplayEffectHandle> Handles = ApplyGameplayEffectToData(TargetData);

	if (ShouldManageEffectRemoval() && Handles.Num() > 0)
	{
		FAppliedEffects AppliedEffects;
		AppliedEffects.Handles = Handles;
		AppliedEffectsMap.Add(Hit.GetActor(), AppliedEffects);
	}
}

TArray<FActiveGameplayEffectHandle> ANinjaCombatCastActor::ApplyGameplayEffectToData(const FGameplayAbilityTargetDataHandle& TargetData)
{
	// Apply Data is a proxy that can be overriden for a specific cast actor.
	//
	// But by default, we want to apply a detached GE Spec to a target. This means we won't rely
	// on the owner's ASC since the owner might not be available anymore.
	//
	const FGameplayTagContainer DynamicTags = GetDynamicGameplayTags();
	const TMap<FGameplayTag, float>& SetByCallerMagnitudes = GetAdditionalSetByCallerMagnitudes();
	return UNinjaCombatFunctionLibrary::ApplyDetachedGameplayEffectSpecToTarget(GameplayEffectHandle, TargetData, this, DynamicTags, SetByCallerMagnitudes);
}

bool ANinjaCombatCastActor::RemoveEffectFromTarget(AActor* Actor)
{
	UAbilitySystemComponent* AbilityComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Actor);
	if (!ShouldManageEffectRemoval() || !IsValid(AbilityComponent))
	{
		return false;
	}

	FAppliedEffects* AppliedEffects = AppliedEffectsMap.Find(Actor);
	if (!AppliedEffects)
	{
		return false;
	}
	
	for (FActiveGameplayEffectHandle& Handle : AppliedEffects->Handles)
	{
		AbilityComponent->RemoveActiveGameplayEffect(Handle);
		Handle.Invalidate();
	}

	AppliedEffectsMap.Remove(Actor);
	return true;
}

void ANinjaCombatCastActor::RemoveAllEffects()
{
	if (!HasAuthority())
	{
		return;
	}
	
	if (AppliedEffectsMap.IsEmpty())
	{
		return;
	}
	
	TArray<TWeakObjectPtr<AActor>> Targets;
	AppliedEffectsMap.GetKeys(Targets);

	for (const TWeakObjectPtr<AActor>& TargetPtr : Targets)
	{
		if (TargetPtr.IsValid() && TargetPtr->IsValidLowLevelFast())
		{
			RemoveEffectFromTarget(TargetPtr.Get());
		}
	}

	AppliedEffectsMap.Empty();
}

FGameplayTagContainer ANinjaCombatCastActor::GetDynamicGameplayTags_Implementation() const
{
	return FGameplayTagContainer::EmptyContainer;
}

TMap<FGameplayTag, float> ANinjaCombatCastActor::GetAdditionalSetByCallerMagnitudes_Implementation() const
{
	return TMap<FGameplayTag, float>();
}

void ANinjaCombatCastActor::TryAlignWithFloor()
{
	if (bTryToAlignWithFloor)
	{
		AlignWithFloor();
	}
}

void ANinjaCombatCastActor::AlignWithFloor_Implementation()
{
	if (!IsValid(CastSphere))
	{
		return;
	}

	const FVector AdjustmentStartLocation = GetActorLocation();
	const FVector Start = AdjustmentStartLocation + FVector(0, 0, FloorHeightDistanceCheck);
	const FVector End = AdjustmentStartLocation - FVector(0, 0, FloorHeightDistanceCheck);
	
	TArray<AActor*> ActorsToIgnore;
	CastSphere->GetOverlappingActors(ActorsToIgnore);

	FCollisionQueryParams Params = FCollisionQueryParams(TEXT("FloorAlignment"));
	Params.bTraceComplex = false;
	Params.AddIgnoredActor(this);
	Params.AddIgnoredActors(ActorsToIgnore);

	FHitResult Hit;
	if (GetWorld()->LineTraceSingleByChannel(Hit, Start, End, FloorTraceChannel, Params))
	{
		// Align the position to stick to the floor.
		const FVector NewLocation = Hit.Location + FloorOffset;
		SetActorLocation(NewLocation);

		// Align rotation with the floor normal.
		const FVector FloorNormal = Hit.Normal;
		const FRotator NewRotation = FRotationMatrix::MakeFromZ(FloorNormal).Rotator();
		SetActorRotation(NewRotation);		
	}
}

bool ANinjaCombatCastActor::ShouldApplyToTarget_Implementation(const AActor* Target)
{
	if (!IsValid(Target))
	{
		return false;
	}

	if (Target == this || Target->IsA(GetClass()))
	{
		return false;
	}
	
	if (bShouldIgnoreSource)
	{
		const AActor* MyOwner = Execute_GetCastOwner(this);
		if (Target == MyOwner)
		{
			return false;
		}

		if (IsValid(MyOwner))
		{
			TArray<AActor*> ActorsToIgnore;
			MyOwner->GetAttachedActors(ActorsToIgnore);
			if (ActorsToIgnore.Contains(Target))
			{
				return false;
			}
		}
	}
	
	return true;
}

void ANinjaCombatCastActor::HandleOverlapBegin_Implementation(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
	UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
	if (HasAuthority())
	{
		TryApplyToTarget(OtherActor);	
	}
}

void ANinjaCombatCastActor::HandleOverlapEnd_Implementation(UPrimitiveComponent* PrimitiveComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
	if (!ShouldManageEffectRemoval())
	{
		return;
	}

	if (HasAuthority())
	{
		RemoveEffectFromTarget(OtherActor);
	}
}

void ANinjaCombatCastActor::TryApplyToTarget(AActor* OtherActor)
{
	if (!ShouldApplyToTarget(OtherActor))
	{
		return;
	}

	if (ShouldManageEffectRemoval() && AppliedEffectsMap.Contains(OtherActor))
	{
		return;
	}

	FHitResult HitResult;
	if (bReinforceHitResults && GetHitResultForTarget(HitResult, OtherActor))
	{
		ApplyEffectToHitResult(HitResult);	
	}
	else
	{
		ApplyEffectToTarget(OtherActor);
	}
}

bool ANinjaCombatCastActor::GetHitResultForTarget(FHitResult& OutHitResult, AActor* OtherActor) const
{
	if (!IsValid(OtherActor))
	{
		return false;
	}

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(HandleCastOverlap));
	TraceParams.TraceTag = TEXT("CastOverlap");
	TraceParams.bReturnPhysicalMaterial = true;
	TraceParams.bTraceComplex = true;
	TraceParams.AddIgnoredActor(this);
	TraceParams.AddIgnoredActor(Execute_GetCastOwner(this));

	return GetWorld()->LineTraceSingleByChannel(OutHitResult, GetActorLocation(), OtherActor->GetActorLocation(), HitResultChannel, TraceParams);
}

void ANinjaCombatCastActor::ResetCastState()
{
	AppliedEffectsMap.Empty();
}