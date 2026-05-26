// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask_NetworkSyncPoint.h"
#include "AbilityTask_NetworkSyncPointWithTimeout.generated.h"

/**
 * Extends the default Network Sync Point, and introduces a timeout so the server has a wait time limit.
 */
UCLASS()
class NINJACOMBAT_API UAbilityTask_NetworkSyncPointWithTimeout : public UAbilityTask_NetworkSyncPoint
{
	
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable)
	FNetworkSyncDelegate OnSyncTimedOut;

	/**
	 * On top of the default behavior from "WaitNetSync", adds a server timeout.
	 *
	 * This allows the server to continue after the defined amount of time expires.
	 * If the timeout is triggered, then "OnSyncTimedOut" will be broadcast.
	 */
	UFUNCTION(BlueprintCallable, Category="NBS|Combat|Tasks|Network Sync Point With Timeout", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "true"))
	static UAbilityTask_NetworkSyncPointWithTimeout* WaitNetSyncWithTimeout(UGameplayAbility* OwningAbility, EAbilityTaskNetSyncType SyncType, float TimeLimit);
	
	virtual void Activate() override;
	virtual void BeginDestroy() override;
	
protected:

	/** Maximum amount of time the server will wait. */
	float TimeLimit;

	/** Handle for this timer. */
	FTimerHandle TimerHandle;

	/**
	 * The waiting time has expired, so we should stop waiting and broadcast.
	 */
	void HandleTimerExpired();
};
