// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatMotionWarpingComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "DrawDebugHelpers.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "AbilitySystem/Interfaces/CombatAbilityDistanceInterface.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"
#include "Kismet/KismetMathLibrary.h"
#include "Runtime/Launch/Resources/Version.h"
#include "TargetingSystem/TargetingPreset.h"
#include "TargetingSystem/TargetingSubsystem.h"
#include "Types/FCombatWarpContext.h"

UNinjaCombatMotionWarpingComponent::UNinjaCombatMotionWarpingComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	MinimalAdjustmentThreshold = 2.f;
	MinimalUpdateThreshold = 5.f;
	MinimalRotationUpdateThreshold = 2.f;
	StableFramesToStopTracking = 3;
	WarpScale = FVector(1.f, 1.f, 0.f);
	bIgnoreRotationRoll = true;
	bAllowMeleePushback = false;
	bEnableDebugMode = false;
}

AActor* UNinjaCombatMotionWarpingComponent::GetTrackedActor(const FName WarpName) const
{
	if (TrackedActors.Contains(WarpName))
	{
		const FCombatWarpContext* WarpContextPtr = TrackedActors.Find(WarpName)->GetPtr<FCombatWarpContext>();
		const TWeakObjectPtr<AActor> WarpTarget = WarpContextPtr ? WarpContextPtr->WarpTarget : nullptr;
		return WarpTarget.IsValid() ? WarpTarget.Get() : nullptr;
	}

	return nullptr;
}

void UNinjaCombatMotionWarpingComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	TArray<FName> WarpNamesToStopTracking;

	for (auto It = TrackedActors.CreateIterator(); It; ++It)
	{
		TPair<FName, FInstancedStruct>& Pair = *It;
		const FName WarpName = Pair.Key;

		const FCombatWarpContext* WarpContextPtr = Pair.Value.GetPtr<FCombatWarpContext>();
		const TWeakObjectPtr<AActor> WarpTarget = WarpContextPtr ? WarpContextPtr->WarpTarget : nullptr;
		const bool bTrackContinuously = WarpContextPtr && WarpContextPtr->bTrackContinuously;

		// This target is either in valid or not viable any longer. Let's clean up and continue.
		if (!WarpTarget.IsValid() || !IsValidTrackedTarget(WarpTarget.Get()))
		{
			AActor* PreviousActor = WarpTarget.Get();
			if (IsValid(PreviousActor))
			{
				UnwatchTrackedActor(WarpName, PreviousActor);
			}

			ClearTrackingState(WarpName);
			RemoveWarpTarget(WarpName);
			It.RemoveCurrent();
			continue;
		}

		FTransform WarpTransform = FTransform::Identity;
		WarpTransform.SetLocation(CalculateWarpLocation(WarpTarget.Get()));
		WarpTransform.SetRotation(CalculateWarpRotation(WarpTarget.Get()).Quaternion());

		const bool bIsMeaningfulUpdate = UpdateTrackingStability(WarpName, WarpTransform);
		if (bIsMeaningfulUpdate)
		{
			AddOrUpdateWarpTargetFromTransform(WarpName, WarpTransform);
			if (bEnableDebugMode)
			{
				DebugWarpLocationAndRotation(WarpName, WarpTarget.Get(), WarpTransform);
			}
		}
		else if (!bTrackContinuously)
		{
			const FCombatWarpTrackingState* TrackingState = WarpTrackingStates.Find(WarpName);
			if (TrackingState && TrackingState->StableFrames >= StableFramesToStopTracking)
			{
				WarpNamesToStopTracking.Add(WarpName);
			}
		}
	}

	for (const FName& WarpName : WarpNamesToStopTracking)
	{
		Execute_StopTrackingWarpTarget(this, WarpName);
	}

	if (!ShouldTickForMotionWarping())
	{
		TrackedActors.Shrink();
		WarpTrackingStates.Shrink();
		SetComponentTickEnabled(false);
	}
}

bool UNinjaCombatMotionWarpingComponent::IsValidTrackedTarget(const AActor* TrackedActor) const
{
	if (!IsValid(TrackedActor) || TrackedActor->IsActorBeingDestroyed() || TrackedActor->IsPendingKillPending() || TrackedActor->IsHidden())
	{
		return false;
	}

	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(TrackedActor);
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		if (ICombatDamageManagerInterface::Execute_IsDead(DamageManager))
		{
			return false;
		}
	}
	
	return true;
}

void UNinjaCombatMotionWarpingComponent::SetCombatWarpTarget_Implementation(const FName WarpName, FInstancedStruct WarpContext)
{
	if (WarpName.IsNone())
	{
		COMBAT_LOG(Error, "Attempt to set a combat warp target without a valid warp name!");
		return;
	}

	const FCombatWarpContext* WarpContextPtr = WarpContext.GetPtr<FCombatWarpContext>();
	if (!WarpContextPtr)
	{
		COMBAT_LOG(Error, "Invalid Warp Context received for Motion Warping!");
		return;
	}

	if (!WarpContextPtr->bHandled)
	{
		const FCombatWarpContext_TargetingPreset* TargetingWarpContextPtr = WarpContext.GetPtr<FCombatWarpContext_TargetingPreset>();
		if (TargetingWarpContextPtr && IsValid(TargetingWarpContextPtr->WarpTargetingPreset))
		{
			COMBAT_LOG(Verbose, "Will retrieve a Combat Target using Targeting Preset.");
			SetCombatWarpTargetFromTargetingPreset(WarpName, WarpContext);
		}
		else
		{
			COMBAT_LOG(Error, "Warp Context missing a valid Targeting Preset for Motion Warping!");
			Execute_ClearCombatWarpTarget(this, WarpName);
		}

		return;
	}
    
	if (WarpContextPtr->bHandled && !WarpContextPtr->WarpTarget.IsValid())
	{
		COMBAT_LOG(Warning, "Provided context does not have a valid target!");
		Execute_ClearCombatWarpTarget(this, WarpName);
		return;
	}

	const AActor* WarpTarget = WarpContextPtr->WarpTarget.Get();
	
	FTransform WarpTransform = FTransform::Identity;
	WarpTransform.SetLocation(CalculateWarpLocation(WarpTarget));
	WarpTransform.SetRotation(CalculateWarpRotation(WarpTarget).Quaternion());

	const FMotionWarpingTarget* WarpTargetData = FindWarpTarget(WarpName);
	const AActor* CurrentTarget = GetTrackedActor(WarpName);
	
	if (WarpTargetData && IsValid(CurrentTarget))
	{
		if (CurrentTarget == WarpTarget)
		{
			const FTransform& ExistingTransform = WarpTargetData->GetTargetTrasform();
			if (!HasMeaningfulTransformDelta(WarpTransform, ExistingTransform))
			{
				return;
			}
		}
		else
		{
			COMBAT_LOG_ARGS(Verbose, "Updating warp target from %s to %s.", *GetNameSafe(CurrentTarget), *GetNameSafe(WarpTarget));
			Execute_ClearCombatWarpTarget(this, WarpName);
		}
	}
	
	if (bEnableDebugMode)
	{
		DebugWarpLocationAndRotation(WarpName, WarpTarget, WarpTransform);    
	}

	AddOrUpdateWarpTargetFromTransform(WarpName, WarpTransform);
}

bool UNinjaCombatMotionWarpingComponent::HasMeaningfulTransformDelta(const FTransform& NewTransform, const FTransform& ExistingTransform) const
{
	const FVector DeltaLocation = NewTransform.GetLocation() - ExistingTransform.GetLocation();
	const bool bLocationChanged = DeltaLocation.SizeSquared() > FMath::Square(MinimalUpdateThreshold);

	const FRotator NewRotation = NewTransform.GetRotation().Rotator();
	const FRotator ExistingRotation = ExistingTransform.GetRotation().Rotator();
	const FRotator DeltaRotation = UKismetMathLibrary::NormalizedDeltaRotator(NewRotation, ExistingRotation);

	const bool bRotationChanged =
		FMath::Abs(DeltaRotation.Pitch) > MinimalRotationUpdateThreshold ||
		FMath::Abs(DeltaRotation.Yaw) > MinimalRotationUpdateThreshold ||
		FMath::Abs(DeltaRotation.Roll) > MinimalRotationUpdateThreshold;

	return bLocationChanged || bRotationChanged;
}

void UNinjaCombatMotionWarpingComponent::SetCombatWarpTargetFromTargetingPreset(const FName WarpName, FInstancedStruct& WarpContext)
{
	if (WarpName.IsNone())
	{
		COMBAT_LOG(Error, "Attempt to set a combat warp target without a valid warp name!");
		return;
	}

	Execute_ClearCombatWarpTarget(this, WarpName);

	const FCombatWarpContext_TargetingPreset* TargetingWarpContextPtr = WarpContext.GetPtr<FCombatWarpContext_TargetingPreset>();
	if (!TargetingWarpContextPtr || !IsValid(TargetingWarpContextPtr->WarpTargetingPreset))
	{
		COMBAT_LOG(Error, "Invalid Warp Context received for Motion Warping!");
		return;
	}

	const UTargetingPreset* TargetingPreset = TargetingWarpContextPtr->WarpTargetingPreset;

	UTargetingSubsystem* TargetingSubsystem = UTargetingSubsystem::Get(GetWorld());
	if (!IsValid(TargetingSubsystem))
	{
		return;
	}

	FTargetingSourceContext SourceContext;
	SourceContext.SourceActor = GetOwner();
	SourceContext.SourceLocation = GetOwner()->GetActorLocation();
	SourceContext.InstigatorActor = GetOwner()->GetInstigator();

	const FTargetingRequestDelegate Delegate = FTargetingRequestDelegate::CreateWeakLambda(this, [this, WarpName, WarpContext](const FTargetingRequestHandle& Handle) mutable { HandleTargetReceived(Handle, WarpName, WarpContext); });
	const FTargetingRequestHandle TargetingHandle = UTargetingSubsystem::MakeTargetRequestHandle(TargetingPreset, SourceContext);

	FTargetingAsyncTaskData& AsyncTaskData = FTargetingAsyncTaskData::FindOrAdd(TargetingHandle);
	AsyncTaskData.bReleaseOnCompletion = true;
	TargetingSubsystem->StartAsyncTargetingRequestWithHandle(TargetingHandle, Delegate);	
}

void UNinjaCombatMotionWarpingComponent::HandleTargetReceived(const FTargetingRequestHandle& TargetingHandle, const FName WarpName, FInstancedStruct& WarpContext)
{
	const UTargetingSubsystem* TargetingSubsystem = UTargetingSubsystem::Get(GetWorld());
	if (!IsValid(TargetingSubsystem))
	{
		COMBAT_LOG(Error, "Targeting Subsystem not valid!");
		return;
	}

	if (WarpName.IsNone())
	{
		COMBAT_LOG(Error, "Invalid with invalid warp name!");
		return;
	}
	
	TArray<AActor*> TargetedActors;
	TargetingSubsystem->GetTargetingResultsActors(TargetingHandle, TargetedActors);
	if (TargetedActors.IsEmpty())
	{
		COMBAT_LOG_ARGS(Verbose, "No valid targets received for warp name %s. Clearing warp target.", *WarpName.ToString());
		Execute_ClearCombatWarpTarget(this, WarpName);
		return;
	}
	
	AActor* WarpTarget = nullptr;
	for (AActor* Target : TargetedActors)
	{
		if (IsValidTrackedTarget(Target))
		{
			WarpTarget = Target;
			break;
		}
	}

	if (!WarpTarget)
	{
		COMBAT_LOG_ARGS(Verbose, "No valid targets received for warp name %s. Clearing warp target.", *WarpName.ToString());
		Execute_ClearCombatWarpTarget(this, WarpName);
		return;
	}

	FCombatWarpContext& WarpContextData = WarpContext.GetMutable<FCombatWarpContext>();
	WarpContextData.bHandled = true;
	WarpContextData.WarpTarget = WarpTarget;
	Execute_SetCombatWarpTarget(this, WarpName, WarpContext);

	if (WarpContextData.bTrackTarget)
	{
		COMBAT_LOG_ARGS(Verbose, "Tracking target %s for warp name %s.", *GetNameSafe(WarpTarget), *WarpName.ToString());
		TrackedActors.Add(WarpName, WarpContext);
		WarpTrackingStates.FindOrAdd(WarpName).Reset();
		WatchTrackedActor(WarpName, WarpTarget);
		SetComponentTickEnabled(true);
	}
}

void UNinjaCombatMotionWarpingComponent::WatchTrackedActor(const FName WarpName, AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(Actor);
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
	{
		FOwnerDiedDelegate DeathDelegate;
		DeathDelegate.BindDynamic(this, &ThisClass::HandleActorUnavailable);
		ICombatDamageManagerInterface::Execute_BindToOwnerDiedDelegate(DamageComponent, DeathDelegate);
	}

	Actor->OnDestroyed.AddUniqueDynamic(this, &ThisClass::HandleActorUnavailable);

	FReverseMotionWarpingTrackedActorMap& Map = ReverseTrackedActors.FindOrAdd(Actor);
	Map.Add(WarpName);
}

void UNinjaCombatMotionWarpingComponent::StopTrackingWarpTarget_Implementation(const FName WarpName)
{
	AActor* TrackedActor = GetTrackedActor(WarpName);
	if (IsValid(TrackedActor))
	{
		UnwatchTrackedActor(WarpName, TrackedActor);
	}
	
	if (TrackedActors.Contains(WarpName))
	{
		TrackedActors.Remove(WarpName);
	}

	ClearTrackingState(WarpName);

	if (!ShouldTickForMotionWarping())
	{
		SetComponentTickEnabled(false);
	}
}

void UNinjaCombatMotionWarpingComponent::UnwatchTrackedActor(const FName WarpName, AActor* Actor)
{
	if (!IsValid(Actor))
	{
		return;
	}

	FReverseMotionWarpingTrackedActorMap* ReverseMap = ReverseTrackedActors.Find(Actor);
	if (!ReverseMap)
	{
		return;
	}

	ReverseMap->WarpNames.Remove(WarpName);

	if (ReverseMap->WarpNames.IsEmpty())
	{
		UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(Actor);
		if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
		{
			ICombatDamageManagerInterface::Execute_UnbindFromOwnerDiedDelegate(DamageComponent, this);
		}

		Actor->OnDestroyed.RemoveDynamic(this, &ThisClass::HandleActorUnavailable);
		ReverseTrackedActors.Remove(Actor);
	}
}

void UNinjaCombatMotionWarpingComponent::ClearCombatWarpTarget_Implementation(const FName WarpName)
{
	Execute_StopTrackingWarpTarget(this, WarpName);
	RemoveWarpTarget(WarpName);
}

void UNinjaCombatMotionWarpingComponent::HandleActorUnavailable(AActor* Actor)
{
	if (!Actor)
	{
		return;
	}

	const FReverseMotionWarpingTrackedActorMap* ReverseListPtr = ReverseTrackedActors.Find(Actor);
	if (!ReverseListPtr)
	{
		return;
	}

	const TArray<FName> WarpNames = ReverseListPtr->WarpNames.Array();
	for (const FName& WarpName : WarpNames)
	{
		Execute_ClearCombatWarpTarget(this, WarpName);
	}
}

FVector UNinjaCombatMotionWarpingComponent::CalculateWarpLocation_Implementation(const AActor* Target) const
{
	check(IsValid(Target));

	const FVector AvatarLocation = GetOwner()->GetActorLocation();
	const FVector EnemyLocation = Target->GetActorLocation();

	FVector DirectionToEnemy = EnemyLocation - AvatarLocation;
	DirectionToEnemy.Normalize();

	FVector WarpLocation = EnemyLocation - DirectionToEnemy;

	ApplyMeleeOptimalDistance(Target, WarpLocation);
	ApplyWarpLocationScale(Target, WarpLocation);
	
	return WarpLocation;
}

void UNinjaCombatMotionWarpingComponent::ApplyMeleeOptimalDistance_Implementation(const AActor* Target, FVector& WarpLocation) const
{
	const UAbilitySystemComponent* AbilityComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!IsValid(AbilityComponent))
	{
		return;
	}

	const UGameplayAbility* AnimatingAbility = nullptr;
#if ENGINE_MAJOR_VERSION < 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION <= 5)
	AnimatingAbility = const_cast<UAbilitySystemComponent*>(AbilityComponent)->GetAnimatingAbility();
#else 
	AnimatingAbility = AbilityComponent->GetAnimatingAbility();
#endif
	
	if (!IsValid(AnimatingAbility) || !AnimatingAbility->Implements<UCombatAbilityDistanceInterface>())
	{
		return;
	}

	const ICombatAbilityDistanceInterface* DistanceProvider = Cast<ICombatAbilityDistanceInterface>(AnimatingAbility);
	if (!DistanceProvider->HasMeleeOptimalDistance())
	{
		return;
	}

	const float MeleeOptimalDistance = DistanceProvider->GetMeleeOptimalDistance();
	const FVector OwnerLocation = GetOwner()->GetActorLocation();
	const float CurrentDistance = FVector::Dist(OwnerLocation, WarpLocation);

	const FVector DirectionToTarget = (WarpLocation - OwnerLocation).GetSafeNormal();
	const float DistanceDelta = CurrentDistance - MeleeOptimalDistance;

	FVector DesiredLocation;
	if (DistanceDelta >= 0.f)
	{
		DesiredLocation = OwnerLocation + DirectionToTarget * MeleeOptimalDistance;
	}
	else
	{
		if (bAllowMeleePushback)
		{
			const FVector TargetLocation = Target->GetActorLocation();
			DesiredLocation = TargetLocation - DirectionToTarget * MeleeOptimalDistance;
		}
		else
		{
			return;
		}
	}

	const float AdjustmentDistance = FVector::Dist(WarpLocation, DesiredLocation);
	if (AdjustmentDistance > MinimalAdjustmentThreshold)
	{
		WarpLocation = DesiredLocation;
	}
}

void UNinjaCombatMotionWarpingComponent::ApplyWarpLocationScale_Implementation(const AActor* Target, FVector& WarpLocation) const
{
	if (WarpScale.IsNearlyZero())
	{
		return;
	}
	
	const FVector AvatarLocation = GetOwner()->GetActorLocation();
	const FVector Delta = WarpLocation - AvatarLocation;
	WarpLocation = AvatarLocation + (Delta * WarpScale);
}

FRotator UNinjaCombatMotionWarpingComponent::CalculateWarpRotation_Implementation(const AActor* Target) const
{
	check(IsValid(Target));

	const FVector AvatarLocation = GetOwner()->GetActorLocation();
	const FVector EnemyLocation = Target->GetActorLocation();
	
	FRotator LookAtRotation = UKismetMathLibrary::FindLookAtRotation(AvatarLocation, EnemyLocation);
	if (bIgnoreRotationRoll)
	{
		LookAtRotation.Roll = GetOwner()->GetActorRotation().Roll;
	}

	return LookAtRotation;
}

bool UNinjaCombatMotionWarpingComponent::ShouldTickForMotionWarping() const
{
	return !TrackedActors.IsEmpty();
}

bool UNinjaCombatMotionWarpingComponent::UpdateTrackingStability(const FName WarpName, const FTransform& NewTransform)
{
	FCombatWarpTrackingState& TrackingState = WarpTrackingStates.FindOrAdd(WarpName);

	if (!TrackingState.bHasLastTransform)
	{
		TrackingState.LastTransform = NewTransform;
		TrackingState.StableFrames = 0;
		TrackingState.bHasLastTransform = true;
		return true;
	}

	const bool bMeaningfulDelta = HasMeaningfulTransformDelta(NewTransform, TrackingState.LastTransform);
	TrackingState.LastTransform = NewTransform;

	if (bMeaningfulDelta)
	{
		TrackingState.StableFrames = 0;
		return true;
	}

	TrackingState.StableFrames++;
	return false;
}

void UNinjaCombatMotionWarpingComponent::ClearTrackingState(const FName WarpName)
{
	WarpTrackingStates.Remove(WarpName);
}

void UNinjaCombatMotionWarpingComponent::DebugWarpLocationAndRotation(const FName WarpName, const AActor* WarpTarget, const FTransform& Transform) const
{
#if WITH_EDITOR
	if (bEnableDebugMode && GetOwner())
	{
		const FVector OwnerLocation = GetOwner()->GetActorLocation();
		const FRotator OwnerRotation = GetOwner()->GetActorRotation();
		
		const FVector Location = Transform.GetLocation();
		const FRotator Rotation = Transform.GetRotation().Rotator();
		
		static constexpr float Radius = 36.f;
		static constexpr int32 Segments = 16;
		static constexpr bool bPersistentLines = false;
		static constexpr float LifeTime = 5.f;

		const FString DebugString = FString::Printf(TEXT("%s (%s)"), *WarpName.ToString(), *GetNameSafe(WarpTarget));
		DrawDebugString(GetWorld(), Location + FVector(0, 0, 40.f), DebugString, nullptr, FColor::Emerald, LifeTime);

		DrawDebugSphere(GetWorld(), Location, Radius, Segments, FColor::Emerald, bPersistentLines, LifeTime);
		DrawDebugSphere(GetWorld(), WarpTarget->GetActorLocation(), Radius, Segments, FColor::Cyan, bPersistentLines, LifeTime);

		static constexpr float ArrowSize = 100.f;
		DrawDebugDirectionalArrow(GetWorld(), OwnerLocation, WarpTarget->GetActorLocation(), ArrowSize, FColor::Emerald, bPersistentLines, LifeTime, 0, 2);

		if (GEngine)
		{
			const FString DebugText = FString::Printf(TEXT("[Warp: %s, Target: %s]\nOwnerLoc: %s\nWarpLoc: %s\nOwnerRot: %s\nWarpRot: %s"),
				*WarpName.ToString(), *GetNameSafe(WarpTarget), *OwnerLocation.ToString(), *Location.ToString(), *OwnerRotation.ToString(), *Rotation.ToString()
			);

			GEngine->AddOnScreenDebugMessage(INDEX_NONE, LifeTime, FColor::Green, DebugText);
			COMBAT_LOG_ARGS(Verbose, "%s", *DebugText);
		}
	}
#endif
}