// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_TargetLock.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatSettings.h"
#include "NinjaCombatTags.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/Effects/CombatEffect_LockedBySource.h"
#include "AbilitySystem/Effects/CombatEffect_LockedOnTarget.h"
#include "AbilitySystem/Tasks/AbilityTask_TrackDistance.h"
#include "AbilityTasks/AbilityTask_PerformTargeting.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"
#include "Interfaces/Components/CombatTargetManagerInterface.h"
#include "TargetingSystem/TargetingPreset.h"
#include "TargetingSystem/TargetingSubsystem.h"

UCombatAbility_TargetLock::UCombatAbility_TargetLock()
{
	bTrackDistance = true;
	bPerformAsyncTargeting = true;
	bMoveToNewTargets = GetDefault<UNinjaCombatSettings>()->bShouldAcquireNextTargetsAutomatically;
	DistanceThreshold = 1500.f;
	AdjacentTargetDistance = 1500.f;
	ActivationOwnedTags.AddTag(Tag_Combat_Input_Block_Camera_Yaw);
	ActivationBlockedTags.AddTag(Tag_Combat_State_Dead);
	TargetLockEffectClass = UCombatEffect_LockedOnTarget::StaticClass();
	SourceLockEffectClass = UCombatEffect_LockedBySource::StaticClass();

	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_TargetLock);
	SetInitialTags(InitialTags);
	
	FAbilityTriggerData& EventTrigger = AbilityTriggers.AddDefaulted_GetRef();
	EventTrigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	EventTrigger.TriggerTag = Tag_Combat_Event_Target_Acquired;
}

bool UCombatAbility_TargetLock::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)
		&& IsValid(GetTargetManagerComponentFromActorInfo());
}

bool UCombatAbility_TargetLock::HasTarget() const
{
	return GetTarget() != nullptr;
}

AActor* UCombatAbility_TargetLock::GetTarget() const
{
	const UActorComponent* TargetManager = GetTargetManagerComponentFromActorInfo();
	if (UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetManager))
	{
		return ICombatTargetManagerInterface::Execute_GetCombatTarget(TargetManager);
	}
	
	return nullptr; 
}

void UCombatAbility_TargetLock::SwitchTarget(const EAdjacentCombatTargetDirection Direction)
{
	const AActor* CurrentTarget = GetTarget();
	if (!IsValid(CurrentTarget))
	{
		// Nothing to switch, we don't have a target.
		return;
	}
	
	AActor* NewTarget = FindAdjacentTarget(Direction);
	if (IsValid(NewTarget) && NewTarget != CurrentTarget)
	{
		HandleNewTarget(NewTarget);
	}
}

void UCombatAbility_TargetLock::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	// Even though it is not common to have costs/cooldowns related to Target Locks,
	// we can't assume that for all scenarios, so let's follow the GAS contract for this ability.
	//
	if (!K2_CommitAbility())
	{
		const FString Message = FString::Printf(TEXT("Unable to activate, cost requirements not met."));
		AddDebugMessage(Message);
		K2_CancelAbility();
		return;
	}

	static constexpr bool bMatchExact = false; 
	TargetEventTask = InitializeEventTask(Tag_Combat_Event_Target, bMatchExact);
	TargetEventTask->ReadyForActivation();	
	
	// The first possible activation happens via a Gameplay Event. This allows external factors
	// to collect a target for us. Most common scenario being the Perception System for AI Agents.
	//
	// At this point we want to ensure that we received a known event and that the optional object
	// in this event contains the appropriate target. Since there are two slots for optional objects,
	// we'll separate the retrieval into another function to provide some flexibility there.
	//
	if (TriggerEventData != nullptr && TriggerEventData->EventTag == Tag_Combat_Event_Target_Acquired)
	{
		UObject* OptionalObject = const_cast<UObject*>(TriggerEventData->OptionalObject.Get());
		AActor* NewTarget = Cast<AActor>(OptionalObject);
		
		if (IsValid(NewTarget) && IsViableTarget(NewTarget))
		{
			const FString Message = FString::Printf(TEXT("Received target %s via Gameplay Event."), *GetNameSafe(NewTarget));
			AddDebugMessage(Message);
			HandleNewTarget(NewTarget);
		}
		else
		{
			const FString Message = FString::Printf(TEXT("Received invalid target via Gameplay Event."));
			AddDebugMessage(Message);			
			K2_CancelAbility();
		}
	}
	
	// If the activation did not happen from an event, then we can follow the default path, which
	// means executing the targeting preset assigned to this ability.
	//
	// We are deliberately not checking for a valid target preset in the "CanActivateAbility" function,
	// because it's expected to be absent for AI agents that will only rely on the Perception System for
	// target acquisition, so no targeting preset.
	//
	else
	{
		CollectTarget(TargetingPreset, bPerformAsyncTargeting);
	}
}

void UCombatAbility_TargetLock::CollectTarget(UTargetingPreset* Preset, const bool bExecuteAsync, const bool bKeepCurrentTargetIfNoResult)
{
	bKeepCurrentTargetOnFailedCollection = bKeepCurrentTargetIfNoResult;
	
	if (IsValid(Preset))
	{
		FinishLatentTask(TargetingTask);
		TargetingTask = nullptr;
		
		TargetingTask = UAbilityTask_PerformTargeting::PerformTargetingRequest(this, Preset, bExecuteAsync);
		TargetingTask->OnTargetReady.AddUniqueDynamic(this, &ThisClass::HandleTargetReady);
		TargetingTask->ReadyForActivation();	
	}
	else
	{
		if (!bKeepCurrentTargetOnFailedCollection)
		{
			K2_CancelAbility();
		}
	}
}

void UCombatAbility_TargetLock::HandleTargetReady(const FTargetingRequestHandle TargetingRequestHandle)
{
	const UTargetingSubsystem* TargetingSubsystem = UTargetingSubsystem::Get(GetWorld());
	check(IsValid(TargetingSubsystem));

	TArray<AActor*> TargetsFound;
	TargetingSubsystem->GetTargetingResultsActors(TargetingRequestHandle, TargetsFound);
	if (TargetsFound.IsEmpty())
	{
		const FString Message = FString::Printf(TEXT("No targets found!"));
		AddDebugMessage(Message);
	}
	
	AActor* NewTarget = TargetsFound.IsValidIndex(0) ? TargetsFound[0] : nullptr;
	if (!IsValid(NewTarget) || !IsViableTarget(NewTarget))
	{
		if (!bKeepCurrentTargetOnFailedCollection)
		{
			DismissCurrentTarget();
			K2_CancelAbility();
		}
		return;
	}
	
	if (NewTarget != GetTarget())
	{
		HandleNewTarget(NewTarget);
	}
}

bool UCombatAbility_TargetLock::IsViableTarget_Implementation(const AActor* NewTarget) const
{
	if (!IsValid(NewTarget))
	{
		return false;
	}
	
	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(NewTarget);
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		return false;
	}
	
	return !ICombatDamageManagerInterface::Execute_IsDead(DamageManager);
}

void UCombatAbility_TargetLock::HandleNewTarget_Implementation(AActor* NewTarget)
{
	if (!IsViableTarget(NewTarget))
	{
		return;
	}

	const AActor* CurrentTarget = GetTarget();
	if (CurrentTarget == NewTarget)
	{
		return;
	}
	
	if (IsValid(CurrentTarget))
	{
		RemoveTargetLockEffect();
		ClearTargetFromOwnerComponent();
		UnbindFromDeathDelegate(CurrentTarget);
	}

	SetTargetOnOwnerComponent(NewTarget);
	BindToDeathDelegate(NewTarget);
	ApplyTargetLockEffect(NewTarget);
	StartTrackingDistance();

	const FString Message = FString::Printf(TEXT("Locked on Target %s."), *GetNameSafe(NewTarget));
	AddDebugMessage(Message);
}

void UCombatAbility_TargetLock::HandleDistanceExceeded_Implementation(const AActor* Target, float Distance)
{
	K2_EndAbility();
}

void UCombatAbility_TargetLock::HandleTargetDeath_Implementation(AActor* Actor)
{
	if (IsValid(Actor))
	{
		UnbindFromDeathDelegate(Actor);
	}

	if (bMoveToNewTargets)
	{
		RemoveTargetLockEffect();
		ClearTargetFromOwnerComponent();
		StopTrackingDistance();

		UTargetingPreset* Preset = IsValid(NextTargetingPreset) ? NextTargetingPreset : TargetingPreset;
		CollectTarget(Preset, bPerformAsyncTargeting, false);
		return;
	}

	DismissCurrentTarget();
	K2_EndAbility();
}

void UCombatAbility_TargetLock::SetTargetOnOwnerComponent(AActor* Target) const
{
	UActorComponent* TargetManager = GetTargetManagerComponentFromActorInfo();
	check(IsValid(TargetManager));
	ICombatTargetManagerInterface::Execute_SetCombatTarget(TargetManager, Target);
}

void UCombatAbility_TargetLock::BindToDeathDelegate(const AActor* Target)
{
	UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(Target);
	if (IsValid(DamageManager))
	{
		FOwnerDiedDelegate Delegate;
		Delegate.BindDynamic(this, &ThisClass::HandleTargetDeath);
		
		ICombatDamageManagerInterface::Execute_UnbindFromOwnerDiedDelegate(DamageManager, this);
		ICombatDamageManagerInterface::Execute_BindToOwnerDiedDelegate(DamageManager, Delegate);
	}
}

void UCombatAbility_TargetLock::ApplyTargetLockEffect(AActor* Target)
{
	RemoveTargetLockEffect();
	
	if (IsValid(TargetLockEffectClass))
	{
		const FGameplayEffectSpecHandle TargetLockSpecHandle = MakeOutgoingGameplayEffectSpec(TargetLockEffectClass);
		ActiveTargetLockEffectHandle = K2_ApplyGameplayEffectSpecToOwner(TargetLockSpecHandle);
	}

	if (IsValid(SourceLockEffectClass))
	{
		const FGameplayEffectSpecHandle LockedBySourceSpecHandle = MakeOutgoingGameplayEffectSpec(SourceLockEffectClass);
		const FGameplayAbilityTargetingLocationInfo TargetingLocation;
		const FGameplayAbilityTargetDataHandle TargetDataHandle = TargetingLocation.MakeTargetDataHandleFromActors({ Target });
		const TArray<FActiveGameplayEffectHandle>& Handles = K2_ApplyGameplayEffectSpecToTarget(LockedBySourceSpecHandle, TargetDataHandle);

		if (!Handles.IsEmpty())
		{
			ActiveSourceLockEffectHandles.Empty();
			ActiveSourceLockEffectHandles.Append(Handles);
		}
	}	
}

void UCombatAbility_TargetLock::StartTrackingDistance()
{
	AActor* CurrentTarget = GetTarget();
	if (!IsValid(CurrentTarget))
	{
		StopTrackingDistance();
		return;
	}
	
	if (bTrackDistance && DistanceThreshold > 0.f)
	{
		if (IsValid(DistanceTask))
		{
			// Just replace the target in the current task. No need to re-instantiate it.
			DistanceTask->SetTarget(CurrentTarget);
		}
		else
		{
			DistanceTask = UAbilityTask_TrackDistance::CreateTask(this, CurrentTarget, DistanceThreshold);
			DistanceTask->OnDistanceExceeded.AddUniqueDynamic(this, &ThisClass::HandleDistanceExceeded);
			DistanceTask->ReadyForActivation();
		}	
	}
	else
	{
		StopTrackingDistance();
	}
}

void UCombatAbility_TargetLock::DismissCurrentTarget()
{
	const AActor* CurrentTarget = GetTarget();
	if (IsValid(CurrentTarget))
	{
		ClearTargetFromOwnerComponent();
		UnbindFromDeathDelegate(CurrentTarget);

		const FString Message = FString::Printf(TEXT("Unlocked from Target."));
		AddDebugMessage(Message);
	}
	
	RemoveTargetLockEffect();
	StopTrackingDistance();
}

AActor* UCombatAbility_TargetLock::FindAdjacentTarget_Implementation(const EAdjacentCombatTargetDirection Direction) const
{
	const APawn* SourcePawn = Cast<APawn>(GetAvatarActorFromActorInfo());
	const AActor* CurrentTarget = GetTarget();
	if (!IsValid(SourcePawn) || !IsValid(CurrentTarget) || AdjacentTargetDistance <= 0.f)
	{
		return nullptr;
	}

	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return nullptr;
	}

	const FVector SourceLocation = SourcePawn->GetActorLocation();

	FVector CurrentDirection = CurrentTarget->GetActorLocation() - SourceLocation;
	CurrentDirection.Z = 0.f;
	if (!CurrentDirection.Normalize())
	{
		return nullptr;
	}

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(FindAdjacentTarget));
	QueryParams.bTraceComplex = false;
	QueryParams.AddIgnoredActor(SourcePawn);
	QueryParams.AddIgnoredActor(CurrentTarget);

	TArray<FOverlapResult> Overlaps;
	const bool bHasOverlaps = World->OverlapMultiByObjectType(Overlaps, SourceLocation, FQuat::Identity, FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(AdjacentTargetDistance), QueryParams);
	if (!bHasOverlaps)
	{
		return nullptr;
	}

	AActor* BestTarget = nullptr;
	float BestSignedAngle = 0.f;
	float BestDistanceSq = TNumericLimits<float>::Max();
	bool bFoundCandidate = false;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		if (!IsValid(Candidate) || Candidate == SourcePawn || Candidate == CurrentTarget)
		{
			continue;
		}

		if (!IsViableTarget(Candidate))
		{
			continue;
		}

		FVector ToCandidate = Candidate->GetActorLocation() - SourceLocation;
		ToCandidate.Z = 0.f;

		const float DistanceSq = ToCandidate.SizeSquared();
		if (DistanceSq <= KINDA_SMALL_NUMBER || DistanceSq > FMath::Square(AdjacentTargetDistance))
		{
			continue;
		}

		if (!ToCandidate.Normalize())
		{
			continue;
		}

		const float Dot = FVector::DotProduct(CurrentDirection, ToCandidate);
		const float Det = CurrentDirection.X * ToCandidate.Y - CurrentDirection.Y * ToCandidate.X;
		const float SignedAngle = FMath::Atan2(Det, Dot);

		const bool bCorrectSide =
			(Direction == EAdjacentCombatTargetDirection::Right && SignedAngle > KINDA_SMALL_NUMBER) ||
			(Direction == EAdjacentCombatTargetDirection::Left && SignedAngle < -KINDA_SMALL_NUMBER);

		if (!bCorrectSide)
		{
			continue;
		}

		if (!bFoundCandidate)
		{
			BestTarget = Candidate;
			BestSignedAngle = SignedAngle;
			BestDistanceSq = DistanceSq;
			bFoundCandidate = true;
			continue;
		}

		const bool bIsBetterAngle =
			(Direction == EAdjacentCombatTargetDirection::Right && SignedAngle < BestSignedAngle) ||
			(Direction == EAdjacentCombatTargetDirection::Left && SignedAngle > BestSignedAngle);

		const bool bSameAngleBetterDistance =
			FMath::IsNearlyEqual(SignedAngle, BestSignedAngle) && DistanceSq < BestDistanceSq;

		if (bIsBetterAngle || bSameAngleBetterDistance)
		{
			BestTarget = Candidate;
			BestSignedAngle = SignedAngle;
			BestDistanceSq = DistanceSq;
		}
	}

	return BestTarget;
}

void UCombatAbility_TargetLock::ClearTargetFromOwnerComponent() const
{
	UActorComponent* TargetManager = GetTargetManagerComponentFromActorInfo();
	if (IsValid(TargetManager))
	{
		ICombatTargetManagerInterface::Execute_SetCombatTarget(TargetManager, nullptr);

		const FString Message = FString::Printf(TEXT("Cleared target."));
		AddDebugMessage(Message);
	}
}

void UCombatAbility_TargetLock::UnbindFromDeathDelegate(const AActor* Target) const
{
	UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(Target);
	if (IsValid(DamageManager))
	{
		ICombatDamageManagerInterface::Execute_UnbindFromOwnerDiedDelegate(DamageManager, this);
	}
}

void UCombatAbility_TargetLock::RemoveTargetLockEffect()
{
	if (ActiveTargetLockEffectHandle.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(ActiveTargetLockEffectHandle);
		ActiveTargetLockEffectHandle.Invalidate();
	}

	if (!ActiveSourceLockEffectHandles.IsEmpty())
	{
		for (FActiveGameplayEffectHandle& Handle : ActiveSourceLockEffectHandles)
		{
			UAbilitySystemComponent* TargetAbilityComponent = Handle.GetOwningAbilitySystemComponent();
			if (IsValid(TargetAbilityComponent) && Handle.IsValid())
			{
				// We need to check for the target ASC since we might be cancelling this ability
				// because the target has died and therefore the ASC might have been destroyed.
				//
				TargetAbilityComponent->RemoveActiveGameplayEffect(Handle);
			}
			Handle.Invalidate();
		}

		ActiveSourceLockEffectHandles.Empty();
	}
}

void UCombatAbility_TargetLock::StopTrackingDistance()
{
	FinishLatentTask(DistanceTask);
	DistanceTask = nullptr;
}

void UCombatAbility_TargetLock::HandleEventReceived_Implementation(const FGameplayEventData Payload)
{
	const FGameplayTag EventTag = Payload.EventTag;
	if (!EventTag.IsValid())
	{
		return;
	}
	
	if (EventTag == Tag_Combat_Event_Target_Scan)
	{
		const bool bKeepCurrentTarget = HasTarget();
		CollectTarget(TargetingPreset, bPerformAsyncTargeting, bKeepCurrentTarget);
	}
	else if (EventTag == Tag_Combat_Event_Target_Left)
	{
		SwitchTarget(EAdjacentCombatTargetDirection::Left);
	}
	else if (EventTag == Tag_Combat_Event_Target_Right)
	{
		SwitchTarget(EAdjacentCombatTargetDirection::Right);
	}
	else if (EventTag == Tag_Combat_Event_Target_Dismissed)
	{
		K2_EndAbility();
	}
}

void UCombatAbility_TargetLock::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	FinishLatentTasks({ TargetingTask, DistanceTask, TargetEventTask });
	DismissCurrentTarget();
	
	TargetingTask = nullptr;
	DistanceTask = nullptr;
	TargetEventTask = nullptr;
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
