// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Types/FCombatAnimationScheduleTypes.h"
#include "UObject/Interface.h"
#include "CombatAnimationScheduledNotifyInterface.generated.h"

UINTERFACE(BlueprintType)
class NINJACOMBAT_API UCombatAnimationScheduledNotifyInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Interface implemented by Anim Notifies or Notify States that support the scheduling system.
 */
class NINJACOMBAT_API ICombatAnimationScheduledNotifyInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Called before scheduling begins.
	 *
	 * Returning true acknowledges that this object is booked and that native Notify instance
	 * execution should be suppressed for this run.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Scheduled Notify")
	bool AcknowledgeScheduledExecution(const FCombatAnimationScheduleContext& Context);
	virtual bool AcknowledgeScheduledExecution_Implementation(const FCombatAnimationScheduleContext& Context) { return false; }
	
	/**
	 * Called when the Anim Notify's scheduled Begin event time is reached.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Scheduled Notify")
	void OnScheduledBegin(const FCombatAnimationScheduleContext& Context);
	virtual void OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context) { }
	
	/**
	 * Called while the scheduled window is active.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Scheduled Notify")
	void OnScheduledTick(const FCombatAnimationScheduleContext& Context, float DeltaTime);
	virtual void OnScheduledTick_Implementation(const FCombatAnimationScheduleContext& Context, float DeltaTime) { }
	
	/**
	 * Called when the scheduled window ends or is interrupted.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Scheduled Notify")
	void OnScheduledEnd(const FCombatAnimationScheduleContext& Context, bool bWasCancelled);
	virtual void OnScheduledEnd_Implementation(const FCombatAnimationScheduleContext& Context, bool bWasCancelled) { }
	
};
