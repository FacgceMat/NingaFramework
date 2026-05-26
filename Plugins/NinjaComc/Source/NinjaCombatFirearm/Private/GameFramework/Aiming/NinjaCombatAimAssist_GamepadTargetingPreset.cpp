// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/Aiming/NinjaCombatAimAssist_GamepadTargetingPreset.h"

#include "Components/NinjaCombatFirearmComponent.h"
#include "Engine/World.h"
#include "TargetingSystem/TargetingPreset.h"
#include "TargetingSystem/TargetingSubsystem.h"

void UNinjaCombatAimAssist_GamepadTargetingPreset::PostInitProperties()
{
	Super::PostInitProperties();
	RecomputeAimConeThreshold();
}

bool UNinjaCombatAimAssist_GamepadTargetingPreset::ResolveAimAssist_Implementation(const AActor* Avatar,
	const UNinjaCombatFirearmComponent* Firearm, const FCombatFirearmAimIntent& AimIntent, const FVector& AimOrigin,
	const FVector& RawAimDirection, FVector& ModifiedAimDirection) const
{
	if (!IsValid(TargetingPreset))
	{
		return false;
	}

	if (AimIntent.AimMode != EFirearmAimMode::Gamepad)
	{
		return false;
	}

	if (!AimIntent.bHasValidAim)
	{
		return false;
	}
	
	UTargetingSubsystem* TargetingSubsystem = UTargetingSubsystem::Get(Avatar->GetWorld());
	if (!TargetingSubsystem)
	{
		return false;
	}
	
	const UObject* SourceObject = Cast<UObject>(Firearm);
	
	FTargetingSourceContext Context;
	Context.SourceObject = const_cast<UObject*>(SourceObject);
	Context.InstigatorActor = const_cast<AActor*>(Avatar);
	Context.SourceActor = Firearm->GetOwner();
	Context.SourceLocation = AimOrigin;
	
	const FTargetingRequestHandle Handle = TargetingSubsystem->MakeTargetRequestHandle(TargetingPreset, Context);
	if (!Handle.IsValid())
	{
		return false;
	}
	
	bool bAssistApplied = false;

	const FVector AimOriginCopy = AimOrigin;
	const FVector RawAimDirectionCopy = RawAimDirection;

	FTargetingRequestDelegate CompletionDelegate;
	CompletionDelegate.BindLambda([this, Avatar, Firearm, AimOriginCopy, RawAimDirectionCopy, &ModifiedAimDirection, &bAssistApplied, TargetingSubsystem](const FTargetingRequestHandle& CompletedHandle)
	{
		TArray<FHitResult> OutTargets;
		TargetingSubsystem->GetTargetingResults(CompletedHandle, OutTargets);
		if (OutTargets.IsEmpty())
		{
			return;
		}

		bAssistApplied = ProcessTargetingResults(Avatar, Firearm, AimOriginCopy, RawAimDirectionCopy, OutTargets, ModifiedAimDirection);
		if (!bAssistApplied)
		{
			LastAssistedTarget.Reset();
		}
	});

	TargetingSubsystem->ExecuteTargetingRequestWithHandle(Handle, CompletionDelegate);
	return bAssistApplied;
}

bool UNinjaCombatAimAssist_GamepadTargetingPreset::ProcessTargetingResults(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm,
	const FVector& AimOrigin, const FVector& RawAimDirection, const TArray<FHitResult>& TargetHits, FVector& OutModifiedDirection) const
{
	const UWorld* World = IsValid(Avatar) ? Avatar->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}

	const float Now = World->GetTimeSeconds();

	// Prefer previously assisted target if still valid.
	if (TryUseStickyTarget(AimOrigin, RawAimDirection, Now, OutModifiedDirection))
	{
		return true;
	}

	float BestDot = -1.f;
	FVector BestDirection = FVector::ZeroVector;
	AActor* BestActor = nullptr;
	float BestDistance = 0.f;
	
	for (const FHitResult& Hit : TargetHits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!IsValid(HitActor))
		{
			continue;
		}

		const FVector ToTarget = HitActor->GetActorLocation() - AimOrigin;
		if (ToTarget.IsNearlyZero())
		{
			continue;
		}

		const FVector TargetDir = ToTarget.GetSafeNormal();
		float Dot = FVector::DotProduct(RawAimDirection, TargetDir);

		// Apply extra resistance when switching targets
		if (LastAssistedTarget.IsValid() && HitActor != LastAssistedTarget.Get())
		{
			Dot -= TargetSwitchDotBonus;
		}

		if (Dot < CachedDotThreshold)
		{
			continue;
		}

		if (Dot > BestDot)
		{
			BestDot = Dot;
			BestDirection = TargetDir;
			BestActor = HitActor;
			BestDistance = ToTarget.Size();
		}
	}

	if (!IsValid(BestActor))
	{
		LastAssistedTarget.Reset();
		return false;
	}

	const float DistanceWeight = ComputeDistanceWeight(BestDistance);
	if (DistanceWeight <= 0.f)
	{
		LastAssistedTarget.Reset();
		return false;
	}

	const float FinalStrength = AssistStrength * DistanceWeight;
	OutModifiedDirection = FMath::Lerp(RawAimDirection, BestDirection, FinalStrength).GetSafeNormal();

	LastAssistedTarget = BestActor;
	LastAssistTime = Now;
	return true;
}

float UNinjaCombatAimAssist_GamepadTargetingPreset::ComputeDistanceWeight(const float Distance) const
{
	if (Distance <= FullStrengthDistance)
	{
		return 1.f;
	}

	if (Distance >= MaxAssistDistance)
	{
		return 0.f;
	}

	const float Alpha = (Distance - FullStrengthDistance) / (MaxAssistDistance - FullStrengthDistance);
	return 1.f - Alpha;
}

bool UNinjaCombatAimAssist_GamepadTargetingPreset::TryUseStickyTarget(const FVector& AimOrigin, 
	const FVector& RawAimDirection, const float CurrentTime, FVector& OutDirection) const
{
	if (!LastAssistedTarget.IsValid())
	{
		return false;
	}

	if (CurrentTime - LastAssistTime > StickinessTimeout)
	{
		return false;
	}

	const FVector ToTarget = LastAssistedTarget->GetActorLocation() - AimOrigin;
	if (ToTarget.IsNearlyZero())
	{
		return false;
	}

	const FVector TargetDir = ToTarget.GetSafeNormal();
	const float Dot = FVector::DotProduct(RawAimDirection, TargetDir);
	if (Dot < CachedDotThreshold)
	{
		return false;
	}

	const float DistanceWeight = ComputeDistanceWeight(ToTarget.Size());
	if (DistanceWeight <= 0.f)
	{
		return false;
	}

	const float FinalStrength = AssistStrength * DistanceWeight;
	OutDirection = FMath::Lerp(RawAimDirection, TargetDir, FinalStrength).GetSafeNormal();
	return true;
}

void UNinjaCombatAimAssist_GamepadTargetingPreset::RecomputeAimConeThreshold()
{
	CachedDotThreshold = FMath::Cos(FMath::DegreesToRadians(AimConeHalfAngleDegrees));
}

#if WITH_EDITOR
void UNinjaCombatAimAssist_GamepadTargetingPreset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	
	const FName ChangedName = PropertyChangedEvent.GetPropertyName();
	if (ChangedName == GET_MEMBER_NAME_CHECKED(ThisClass, AimConeHalfAngleDegrees))
	{
		RecomputeAimConeThreshold();
	}
}
#endif
