// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilityTask_PlayCombatAnimation.h"
#include "Types/FCombatAnimationScheduleTypes.h"
#include "AbilityTask_PlayCombatAnimationWithScheduledEvents.generated.h"

/**
 * Adds scheduling behaviors to the base Play Animation Task.
 * 
 * This will evaluate the animation, gather relevant notifies and, instead of relying
 * on them for gameplay events, it will schedule them at the right time. 
 */
UCLASS()
class NINJACOMBAT_API UAbilityTask_PlayCombatAnimationWithScheduledEvents : public UAbilityTask_PlayCombatAnimation
{
	
	GENERATED_BODY()
	
public:
	
	UAbilityTask_PlayCombatAnimationWithScheduledEvents();
	
	// -- Begin Ability Task implementation
	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;
	virtual void HandleGameplayAbilityCancelled() override;
	virtual void MoveToSection(FName SectionName) override;
	virtual void SetNextSection(FName CurrentSectionName, FName NextSectionName) override;
	virtual void OnDestroy(bool bInOwnerFinished) override;
	virtual void ExternalCancel() override;
	// -- End Ability Task implementation
	
protected:

	/** 
	 * Evaluates the current animation montage set for this task and creates a timeline.
	 * The timeline includes all compatible notifies/states that accepted the scheduler. 
	 */
	void CreateTimelineForEntireMontage();
	
	/** 
	 * Evaluates the montage from the provided section name.
	 * The timeline includes all compatible notifies/states that accepted the scheduler.
	 */
	void CreateTimelineFromSection(const FName SectionName);
	
	/** 
	 * Advances the entire timeline, providing the time difference between frames.
	 */
	void AdvanceTimeline(float DeltaTime);
	
	/** 
	 * Truncates the timeline, after the provided time.
	 */
	void TruncateTimelineAt(float CutTime);
	
	/** 
	 * Appends the montage time to the timeline.
	 */
	void AppendTimelineFromMontageTime(const float MontageStartTime, const float SchedulerStartTime);
	
	/** 
	 * Ensures that all active notifies are closed and the internal cache is reset.
	 */
	void CloseActiveNotifies(bool bWasCancelled);
	
	/** 
	 * Cancels the timeline, due to external cancellation.
	 */
	void CancelTimeline();
	
	static USkeletalMeshComponent* ResolveCombatMesh(const AActor* Avatar);
	
private:

	/** Checks if the timeline is currently active. */
	bool bTimelineActive = false;
	
	/** Identifies the current timeline. */
	uint32 SchedulerExecutionId = 0;
	
	/** Elapsed time in the timeline. */
	float TimelineElapsedTime = 0.f;
	
	/** Last position so we can detect sections looping. */
	float PreviousMontagePosition = 0.f;
	
	/** Runtime state for all scheduled notifies. */
	FCombatAnimationTimelineRuntime RuntimeState;

	FCombatAnimationScheduleContext MakeContext(const FCombatScheduledNotify& Scheduled, float ElapsedSinceBegin) const;
	
	template<typename Func>
	void ForEachActiveNotify(Func&& Callback)
	{
		check(RuntimeState.ActiveTimeline.IsSet());
		FCombatAnimationSectionTimeline& Timeline = RuntimeState.ActiveTimeline.GetValue();

		for (int32 ActiveIdx = RuntimeState.ActiveNotifyIndexes.Num() - 1; ActiveIdx >= 0; --ActiveIdx)
		{
			const int32 NotifyIndex = RuntimeState.ActiveNotifyIndexes[ActiveIdx];
			FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies[NotifyIndex];

			UObject* NotifyObject = Scheduled.NotifyObject.Get();
			if (!NotifyObject)
			{
				RuntimeState.ActiveNotifyIndexes.RemoveAtSwap(ActiveIdx);
				continue;
			}

			const bool bKeepActive = Callback(Scheduled, NotifyObject);
			if (!bKeepActive)
			{
				RuntimeState.ActiveNotifyIndexes.RemoveAtSwap(ActiveIdx);
			}
		}
	}	
};
