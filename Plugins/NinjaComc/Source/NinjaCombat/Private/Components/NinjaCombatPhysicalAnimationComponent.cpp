// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatPhysicalAnimationComponent.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "Components/ShapeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/HitResult.h"
#include "Interfaces/CombatProjectileInterface.h"
#include "Interfaces/CombatSystemInterface.h"
#include "Kismet/KismetMathLibrary.h"

UNinjaCombatPhysicalAnimationComponent::UNinjaCombatPhysicalAnimationComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bEnabledMeshPhysics = false;
	bEnableDebugMode = false;
	ImpactReactionTimeLeft = 0.f;
	Settings = FCombatPhysicalAnimationSettings();
	DefaultMeshCollision = ECollisionEnabled::QueryOnly;
	MeshCollisionDuringPhysicsSimulation = ECollisionEnabled::PhysicsOnly;
}

void UNinjaCombatPhysicalAnimationComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		USkeletalMeshComponent* Mesh = ICombatSystemInterface::Execute_GetCombatMesh(GetOwner());
		if (IsValid(Mesh))
		{
			SetSkeletalMeshComponent(Mesh);
			DefaultMeshCollision = Mesh->GetCollisionEnabled();
		}
	}
}

void UNinjaCombatPhysicalAnimationComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// Even though the test for "bEnabledMeshPhysics" is likely being done in "Handle Simulation Reset",
	// we'll add a safeguard check here which also keeps "IsMeshReady" from running unnecessarily.  
	if (bEnabledMeshPhysics && IsMeshReadyForPhysicalAnimation())
	{
		HandleSimulationReset(DeltaTime);
	}
}

bool UNinjaCombatPhysicalAnimationComponent::GetImpactSettings_Implementation(FCombatPhysicalAnimationSettings& OutSettings) const
{
	OutSettings = Settings;
	return true;
}

bool UNinjaCombatPhysicalAnimationComponent::ShouldReactToImpact_Implementation(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context) const
{
	FGameplayTagContainer OwnerTags; FGameplayTagContainer EffectTags; 
	Context.GetOwnedGameplayTags(OwnerTags, EffectTags);

	if (EffectTags.HasTagExact(Tag_Combat_Effect_Damage_Invulnerable))
	{
		// The owner fully avoided the damage from invulnerability.
		return false;
	}

	// Perform all checks to see if the mesh is in a valid state.
	return IsMeshReadyForPhysicalAnimation();
}

void UNinjaCombatPhysicalAnimationComponent::HandleImpact_Implementation(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context)
{
	if (!Execute_ShouldReactToImpact(this, EffectCauser, Context))
	{
		COMBAT_LOG(Verbose, "Physical Reaction ignored.");
		return;	
	}
	
	USkeletalMeshComponent* MyMesh = GetSkeletalMesh();
	if (!IsValid(MyMesh) || !IsValid(EffectCauser) || !Context.IsValid())
	{
		COMBAT_LOG(Warning, "Invalid configuration for Physical Animation!");
		return;
	}

	FCombatPhysicalAnimationSettings ImpactSettings;
	if (!Execute_GetImpactSettings(this, ImpactSettings))
	{
		COMBAT_LOG(Warning, "No settings found for the incoming hit!");
		return;
	}
	
	FHitResult Hit(ForceInit);
	if (Context.GetHitResult() != nullptr)
	{
		Hit = *Context.GetHitResult();
	}
	
	const FName ImpactBone = GetBoneName(ImpactSettings, Hit);
	if (ImpactBone == NAME_None)
	{
		COMBAT_LOG(Warning, "Impact bone name is 'None'. Will not handle physical animation!");
		return;
	}

	// Evaluate raw strength to see if this hit should trigger a reaction.
	//
	const float ReactionMultiplier = ImpactReactionTimeLeft > 0.f ? FMath::Clamp(ImpactSettings.ActiveReactionStrengthMultiplier, 0.1f, 1.f) : 1.f;
	const float RawStrength = GetStrength(ImpactSettings, EffectCauser);
	const float Strength = RawStrength * ReactionMultiplier;
	if (Strength < ImpactSettings.MinImpactStrengthThreshold)
	{
		return;
	}

	const float StrengthAlpha = FMath::Clamp(Strength / ImpactSettings.MaxImpactStrength, 0.f, 1.f);
	const float DynamicBlendWeight = FMath::Lerp(0.f, ImpactSettings.MaxBlendWeight, StrengthAlpha);

	// We don't need to enable physics multiple times, we can do this on the first hit only.
	// Follow-up attacks will just apply the blend weight, impact and reset the timer.
	//
	if (!bEnabledMeshPhysics)
	{
		static constexpr bool bIncludeSelf = true;
		static constexpr bool bNewSimulate = true;
		static constexpr bool bClearNotFound = false;

		MyMesh->SetCollisionEnabled(MeshCollisionDuringPhysicsSimulation);
		MyMesh->SetAllBodiesBelowSimulatePhysics(ImpactBone, bNewSimulate, bIncludeSelf);

		ApplyPhysicalAnimationProfileBelow(ImpactBone, ImpactSettings.ProfileName, bIncludeSelf, bClearNotFound);
		bEnabledMeshPhysics = true;
	}

	MyMesh->SetAllBodiesBelowPhysicsBlendWeight(ImpactBone, DynamicBlendWeight);

	const FVector Impulse = CalculateImpulse(Hit, Strength);
	static constexpr bool bImpulseAsVelocity = true;
	MyMesh->AddImpulse(Impulse, ImpactBone, bImpulseAsVelocity);

	const float AdditionalTime = ImpactReactionTimeLeft > 0.f ? ImpactSettings.FollowUpReactionTime : ImpactSettings.DefaultReactionTime; 
	ImpactReactionTimeLeft += AdditionalTime;
	ImpactReactionTimeLeft = FMath::Clamp(ImpactReactionTimeLeft, 0.f, ImpactSettings.MaxReactionTime);

	DebugPhysicalHitInformation(ImpactBone, Strength, DynamicBlendWeight, Impulse);
}

void UNinjaCombatPhysicalAnimationComponent::HandleSimulationReset_Implementation(const float DeltaTime)
{
	USkeletalMeshComponent* MyMesh = GetSkeletalMesh();
	if (!bEnabledMeshPhysics || !IsValid(MyMesh))
	{
		return;
	}
	
	FCombatPhysicalAnimationSettings ImpactSettings;
	if (!Execute_GetImpactSettings(this, ImpactSettings))
	{
		COMBAT_LOG(Warning, "No settings found for the incoming hit!");
		return;
	}	
	
	static constexpr float FullKinematicBlend = 0.f;
	ImpactReactionTimeLeft = UKismetMathLibrary::FInterpTo(ImpactReactionTimeLeft, FullKinematicBlend, DeltaTime, ImpactSettings.KinematicInterpSpeed);
	ImpactReactionTimeLeft = FMath::Max(FullKinematicBlend, ImpactReactionTimeLeft);

	if (ImpactReactionTimeLeft > FullKinematicBlend)
	{
		static constexpr bool bSkipCustomPhysics = false;
		static constexpr bool bIncludeSelf = true;
		
		const float BlendWeight = FMath::Min(ImpactSettings.MaxBlendWeight, ImpactReactionTimeLeft);
		MyMesh->SetAllBodiesBelowPhysicsBlendWeight(ImpactSettings.BaseBoneName, BlendWeight, bSkipCustomPhysics, bIncludeSelf);
	}
	else
	{
		static constexpr bool bNewSimulate = false;
		static constexpr bool bIncludeSelf = true;
		
		MyMesh->SetAllBodiesBelowSimulatePhysics(ImpactSettings.BaseBoneName, bNewSimulate, bIncludeSelf);
		MyMesh->SetCollisionEnabled(DefaultMeshCollision);

		bEnabledMeshPhysics = false;
		ImpactReactionTimeLeft = 0.f;
	}
}

bool UNinjaCombatPhysicalAnimationComponent::IsMeshReadyForPhysicalAnimation() const
{
	if (!IsRegistered() || !HasBeenInitialized() || !HasBegunPlay() || !GetWorld())
	{
		return false;
	}

	const AActor* Owner = GetOwner();
	if (!IsValid(Owner) || !Owner->HasActorBegunPlay())
	{
		return false;
	}

	USkeletalMeshComponent* Mesh = UNinjaCombatFunctionLibrary::GetCombatMesh(Owner);
	if (!IsValid(Mesh) || !Mesh->IsRegistered() || Mesh->GetBoneSpaceTransforms().IsEmpty())
	{
		return false;
	}

	if (Mesh->Bodies.Num() == 0 || !Mesh->GetPhysicsAsset())
	{
		return false;
	}

	return true;
}

FName UNinjaCombatPhysicalAnimationComponent::GetBoneName(const FCombatPhysicalAnimationSettings& Context, const FHitResult& Hit)
{
	// Handle override case first for clarity.
	if (Context.bOverrideAllBoneImpacts)
	{
		return Context.BoneReplacement;
	}

	if (!Hit.bBlockingHit)
	{
		return NAME_None;
	}

	FName Bone = Hit.BoneName;

	// If no bone is specified, try to infer it from the component's attach socket.
	if (Bone.IsNone())
	{
		if (const UPrimitiveComponent* CollisionComponent = Hit.GetComponent())
		{
			if (CollisionComponent->IsA<UShapeComponent>())
			{
				Bone = CollisionComponent->GetAttachSocketName();
			}
		}
	}

	// Replace bone if a mapping is provided in the context.
	if (const FName* Replacement = Context.BoneReplacements.Find(Bone))
	{
		return *Replacement;
	}

	return Bone;
}

float UNinjaCombatPhysicalAnimationComponent::GetStrength(const FCombatPhysicalAnimationSettings& Context, const AActor* EffectCauser)
{
	if (IsValid(EffectCauser))
	{
		if (EffectCauser->Implements<UCombatMeleeInterface>())
		{
			return ICombatMeleeInterface::Execute_GetMeleeHitPhysicalStrength(EffectCauser);
		}

		if (EffectCauser->Implements<UCombatProjectileInterface>())
		{
			return ICombatProjectileInterface::Execute_GetProjectileImpactStrength(EffectCauser);	
		}
	}

	return Context.DefaultStrength;
}

FVector UNinjaCombatPhysicalAnimationComponent::CalculateImpulse(const FHitResult& Hit, const float Strength)
{
	FVector Direction = Hit.TraceEnd - Hit.TraceStart;
	Direction.Normalize();
	return Direction * Strength;
}

void UNinjaCombatPhysicalAnimationComponent::SetImpactSettings_Implementation(const FCombatPhysicalAnimationSettings& NewSettings)
{
	Settings = NewSettings;
}

void UNinjaCombatPhysicalAnimationComponent::DebugPhysicalHitInformation(const FName BoneName, const float Strength, float BlendWeight, const FVector& Impulse) const
{
#if WITH_EDITOR
	if (bEnableDebugMode && GetOwner() && GEngine && GetWorld())
	{
		const FString DebugText = FString::Printf(TEXT("[Physical Hit]\nBone: %s\nStrength: %.1f\nBlendWeight: %.2f\nTimeLeft: %.2f\nImpulse: %s"),
			*BoneName.ToString(),
			Strength,
			BlendWeight,
			ImpactReactionTimeLeft,
			*Impulse.ToCompactString()
		);

		GEngine->AddOnScreenDebugMessage(INDEX_NONE, 5.f, FColor::Green, DebugText);
		COMBAT_LOG_ARGS(Verbose, "%s", *DebugText);
	}
#endif
}