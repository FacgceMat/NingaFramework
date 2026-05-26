// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"
#include "FCombatAnimationScheduleTypes.generated.h"

class UAnimMontage;
class UGameplayAbility;
class USkeletalMeshComponent;

/**
 * Represents a single notify or notify state booked for scheduled execution within an animation section.
 * All timing values are expressed relative to the start of the current section execution.
 */
USTRUCT()
struct NINJACOMBAT_API FCombatScheduledNotify
{
	GENERATED_BODY()

	/** Weak reference to the notify or notify state object. */
	UPROPERTY()
	TWeakObjectPtr<UObject> NotifyObject;

	/** Mesh captured when this scheduled execution was created. */
	UPROPERTY()
	TWeakObjectPtr<USkeletalMeshComponent> Mesh;

	/** Time (in seconds) when this notify/state should begin execution. */
	UPROPERTY()
	float BeginTime = 0.f;

	/** Time (in seconds) when this notify/state should end execution. */
	UPROPERTY()
	float EndTime = 0.f;

	/** Whether the scheduled begin has already been fired. */
	UPROPERTY(Transient)
	bool bBeginFired = false;

	/** Whether the scheduled end has already been fired. */
	UPROPERTY(Transient)
	bool bEndFired = false;

	/** Returns the total scheduled duration for this notify/state. */
	float GetDuration() const
	{
		return EndTime - BeginTime;
	}
};

/**
 * Describes all scheduled notify executions for a single animation section run.
 * A new section timeline is built when the scheduler deliberately starts or loops a montage section.
 */
USTRUCT()
struct NINJACOMBAT_API FCombatAnimationSectionTimeline
{
	GENERATED_BODY()

	/** Name of the montage section this timeline represents. */
	UPROPERTY()
	FName SectionName = NAME_None;

	/** Montage time for the section start location. */
	UPROPERTY()
	float SectionStartMontageTime = 0.f;
	
	/** World time at which this section execution began. */
	UPROPERTY()
	float SectionStartWorldTime = 0.f;

	/** Total duration of the section, already play-rate adjusted. */
	UPROPERTY()
	float SectionDuration = 0.f;

	/** All scheduled notifies and notify states for this section execution. */
	UPROPERTY()
	TArray<FCombatScheduledNotify> ScheduledNotifies;

	/** Returns true if the section execution time has fully elapsed. */
	bool IsComplete(const float CurrentWorldTime) const
	{
		return CurrentWorldTime - SectionStartWorldTime >= SectionDuration;
	}
};

/**
 * Runtime execution state for a scheduled animation section.
 */
USTRUCT()
struct NINJACOMBAT_API FCombatAnimationTimelineRuntime
{
	GENERATED_BODY()

	/** Currently active section timeline, if any. */
	TOptional<FCombatAnimationSectionTimeline> ActiveTimeline;

	/** Active notify indexes, ordered by their execution time */
	TArray<int32> ActiveNotifyIndexes;

	/** Total time in the timeline, which may not be the same as animation time. */
	float TimelineElapsedTime = 0.f;
	
	/** Current section that's been deliberately set. */
	FName CurrentSection = NAME_None;
	
	/** Next section that's been deliberately set.. */
	FName QueuedNextSection = NAME_None;
	
	/** Informs if we are in a loop. */
	bool bReplayCurrentSection = false;
	
	/** Clears all runtime state without invoking any lifecycle callbacks. */
	void Reset()
	{
		ActiveTimeline.Reset();
		ActiveNotifyIndexes.Reset();
		TimelineElapsedTime = 0.f;
		CurrentSection = NAME_None;
		QueuedNextSection = NAME_None;
		bReplayCurrentSection = false;
	}
};

/**
 * Stable execution context shared across all scheduled animation lifecycle calls.
 *
 * This struct represents *who* is executing, *what* animation is being played,
 * and *how long* the current section has been running.
 *
 * It intentionally excludes transient event data such as delta time or
 * cancellation reason, which are provided by the lifecycle events themselves.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FCombatAnimationScheduleContext
{
	
	GENERATED_BODY()
	
	/** Skeletal mesh component playing the animation. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	TObjectPtr<USkeletalMeshComponent> Mesh = nullptr;

	/** Animation asset driving this scheduled execution (typically a montage). */
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	TObjectPtr<UAnimMontage> Animation = nullptr;

	/** Gameplay ability that owns this animation execution. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	TObjectPtr<UGameplayAbility> Ability = nullptr;

	/** Avatar actor executing the ability. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	TObjectPtr<AActor> Avatar = nullptr;

	/** Total time elapsed since the current animation section began executing .*/
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	float ElapsedTime = 0.f;

	/** Duration of notify states. Always zero for notifies. */
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	float Duration = 0.f;
	
	/** Identifier of this timeline */
	UPROPERTY(BlueprintReadOnly, Category = "Animation Schedule Context")
	int32 SchedulerExecutionId = INDEX_NONE;
	
	FCombatAnimationScheduleContext() = default;

	FCombatAnimationScheduleContext(USkeletalMeshComponent* InMesh, UAnimMontage* InAnimation, UGameplayAbility* InAbility, AActor* InAvatar)
		: Mesh(InMesh), Animation(InAnimation), Ability(InAbility), Avatar(InAvatar)
	{
		ElapsedTime = 0.f;
		Duration = 0.f;
	}
	
	static FCombatAnimationScheduleContext MakeFromNotify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
	{
		FCombatAnimationScheduleContext Context;
		Context.Mesh = MeshComp;
		Context.Animation = Cast<UAnimMontage>(Animation);
		Context.Avatar = MeshComp ? MeshComp->GetOwner() : nullptr;
		return Context;
	}

	static FCombatAnimationScheduleContext MakeFromNotifyState(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const float Duration, const float ElapsedTime)
	{
		FCombatAnimationScheduleContext Context;
		Context.Mesh = MeshComp;
		Context.Animation = Cast<UAnimMontage>(Animation);
		Context.Avatar = MeshComp ? MeshComp->GetOwner() : nullptr;
		Context.Duration = Duration;
		Context.ElapsedTime = ElapsedTime;
		return Context;
	}
};
