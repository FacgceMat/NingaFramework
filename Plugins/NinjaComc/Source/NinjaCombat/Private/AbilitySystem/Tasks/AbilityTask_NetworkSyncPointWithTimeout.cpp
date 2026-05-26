// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Tasks/AbilityTask_NetworkSyncPointWithTimeout.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatLog.h"
#include "TimerManager.h"
#include "Engine/World.h"

UAbilityTask_NetworkSyncPointWithTimeout* UAbilityTask_NetworkSyncPointWithTimeout::WaitNetSyncWithTimeout(
	UGameplayAbility* OwningAbility, const EAbilityTaskNetSyncType SyncType, const float TimeLimit)
{
	UAbilityTask_NetworkSyncPointWithTimeout* MyObj = NewAbilityTask<UAbilityTask_NetworkSyncPointWithTimeout>(OwningAbility);
	MyObj->SyncType = SyncType;
	MyObj->TimeLimit = TimeLimit;
	return MyObj;
}

void UAbilityTask_NetworkSyncPointWithTimeout::Activate()
{
	Super::Activate();

	if (!IsActive())
	{
		// The base implementation might end the task right away.
		// That happens if we are not waiting for a replicated event.
		return;
	}

	// If the server is waiting, we are the server, not a local client,
	// and we actually have a valid maximum waiting time set (time > 0).
	if (SyncType != EAbilityTaskNetSyncType::OnlyClientWait && IsForRemoteClient() && !FMath::IsNearlyZero(TimeLimit))
	{
		if (AbilitySystemComponent.IsValid())
		{
			const UWorld* World = AbilitySystemComponent->GetWorld();
			if (IsValid(World))
			{
				World->GetTimerManager().SetTimer(TimerHandle, this, &ThisClass::HandleTimerExpired, TimeLimit, false);
			}
		}
	}
}

void UAbilityTask_NetworkSyncPointWithTimeout::BeginDestroy()
{
	// Cancel the timer, to make sure we won't trigger this even after a successful sync.
	if (AbilitySystemComponent.IsValid())
	{
		const UWorld* World = AbilitySystemComponent->GetWorld();
		if (IsValid(World))
		{
			World->GetTimerManager().ClearTimer(TimerHandle);
			TimerHandle.Invalidate();
		}
	}
	
	Super::BeginDestroy();
}

void UAbilityTask_NetworkSyncPointWithTimeout::HandleTimerExpired()
{
	COMBAT_LOG_ARGS(Warning,
		"NetSync point timed out after %f seconds, for ability %s",
		TimeLimit, *GetNameSafe(Ability));
	
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnSyncTimedOut.Broadcast();
	}
	
	EndTask();
}
