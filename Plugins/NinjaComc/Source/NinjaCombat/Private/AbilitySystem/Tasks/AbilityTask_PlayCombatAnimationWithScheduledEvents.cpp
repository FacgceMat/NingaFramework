// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Tasks/AbilityTask_PlayCombatAnimationWithScheduledEvents.h"

#include "AbilitySystem/NinjaCombatGameplayAbility.h"
#include "AbilitySystem/Interfaces/CombatAnimationScheduledNotifyInterface.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Interfaces/CombatSystemInterface.h"

UAbilityTask_PlayCombatAnimationWithScheduledEvents::UAbilityTask_PlayCombatAnimationWithScheduledEvents()
{
	bTickingTask = true;
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::Activate()
{
	CreateTimelineForEntireMontage();
	
	TimelineElapsedTime = 0.f;
	PreviousMontagePosition = 0.f;
	bTimelineActive = RuntimeState.ActiveTimeline.IsSet();
	
	Super::Activate();
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::TickTask(const float DeltaTime)
{
	Super::TickTask(DeltaTime);
	if (bTimelineActive && RuntimeState.ActiveTimeline.IsSet())
	{
		AdvanceTimeline(DeltaTime);
	}
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::CreateTimelineForEntireMontage()
{
	check(MontageToPlay);

	++SchedulerExecutionId;
	
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const float MontageLength = MontageToPlay->GetPlayLength();
	if (MontageLength <= 0.f)
	{
		return;
	}

	const float PlayRate = GetPlayRate();
	if (PlayRate <= 0.f)
	{
		return;
	}

	const float TimelineDuration = MontageLength / PlayRate;

	FCombatAnimationSectionTimeline Timeline;
	Timeline.SectionName = NAME_None;
	Timeline.SectionStartWorldTime = World->GetTimeSeconds();
	Timeline.SectionDuration = TimelineDuration;
	Timeline.SectionStartMontageTime = 0.f;

	AActor* Avatar = GetAvatarActor();
	USkeletalMeshComponent* Mesh = ResolveCombatMesh(Avatar);

	for (const FAnimNotifyEvent& NotifyEvent : MontageToPlay->Notifies)
	{
		UObject* NotifyObject = NotifyEvent.Notify;
		if (!IsValid(NotifyObject))
		{
			NotifyObject = NotifyEvent.NotifyStateClass;
			if (!IsValid(NotifyObject))
			{
				continue;	
			}
		}

		if (!NotifyObject->Implements<UCombatAnimationScheduledNotifyInterface>())
		{
			continue;
		}

		const float NotifyTime = NotifyEvent.GetTriggerTime();
		if (NotifyTime < 0.f || NotifyTime > MontageLength)
		{
			continue;
		}

		const float BeginTime = NotifyTime / PlayRate;
		float EndTime = BeginTime;

		// If this is a Notify State class, then get additional details.
		if (NotifyEvent.NotifyStateClass)
		{
			const float StateDuration = NotifyEvent.GetDuration();
			EndTime = BeginTime + (StateDuration / PlayRate);
		}

		if (!IsValid(Mesh))
		{
			continue;
		}
		
		FCombatAnimationScheduleContext Context;
		Context.Mesh = Mesh;
		Context.Animation = MontageToPlay;
		Context.Ability = Ability;
		Context.Avatar = Avatar;
		Context.Duration = EndTime - BeginTime;
		Context.ElapsedTime = 0.f;
		Context.SchedulerExecutionId = SchedulerExecutionId;

		const bool bAccepted = ICombatAnimationScheduledNotifyInterface::Execute_AcknowledgeScheduledExecution(NotifyObject, Context);
		if (!bAccepted)
		{
			continue;
		}

		FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies.AddDefaulted_GetRef();
		Scheduled.NotifyObject = NotifyObject;
		Scheduled.Mesh = Mesh;
		Scheduled.BeginTime = BeginTime;
		Scheduled.EndTime = EndTime;
	}

	// Sort notifies by their start time, so we can get them in order.
	Timeline.ScheduledNotifies.Sort([](const FCombatScheduledNotify& A, const FCombatScheduledNotify& B)
		{ return A.BeginTime < B.BeginTime; });

	RuntimeState.ActiveTimeline = MoveTemp(Timeline);
	RuntimeState.ActiveNotifyIndexes.Reset();
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::CreateTimelineFromSection(const FName SectionName)
{
	check(MontageToPlay);
	
	const UWorld* World = GetWorld();
	if (!World)
	{
		return;
	}

	const int32 SectionIndex = MontageToPlay->GetSectionIndex(SectionName);
	if (SectionIndex == INDEX_NONE)
	{
		return;
	}

	const float PlayRate = GetPlayRate();
	if (PlayRate <= 0.f)
	{
		return;
	}

	float SectionStartTime;
	float SectionEndTime; 
	MontageToPlay->GetSectionStartAndEndTime(SectionIndex, SectionStartTime, SectionEndTime);
	const float SectionLength = MontageToPlay->GetSectionLength(SectionIndex);
	
	if (SectionLength <= 0.f)
	{
		return;
	}

	const float SectionDuration = SectionLength / PlayRate;

	FCombatAnimationSectionTimeline Timeline;
	Timeline.SectionName = SectionName;
	Timeline.SectionStartWorldTime = World->GetTimeSeconds();
	Timeline.SectionDuration = SectionDuration;
	Timeline.SectionStartMontageTime = SectionStartTime;

	AActor* Avatar = GetAvatarActor();
	USkeletalMeshComponent* Mesh = ResolveCombatMesh(Avatar);

	for (const FAnimNotifyEvent& NotifyEvent : MontageToPlay->Notifies)
	{
		UObject* NotifyObject = NotifyEvent.Notify;
		if (!IsValid(NotifyObject))
		{
			NotifyObject = NotifyEvent.NotifyStateClass;
			if (!IsValid(NotifyObject))
			{
				continue;	
			}
		}

		if (!NotifyObject->Implements<UCombatAnimationScheduledNotifyInterface>())
		{
			continue;
		}

		const float NotifyTime = NotifyEvent.GetTriggerTime();
		if (NotifyTime < SectionStartTime || NotifyTime >= (SectionStartTime + SectionLength))
		{
			continue;
		}

		const float BeginTime = (NotifyTime - SectionStartTime) / PlayRate;

		float EndTime = BeginTime;
		if (NotifyEvent.NotifyStateClass)
		{
			EndTime += NotifyEvent.GetDuration() / PlayRate;
		}

		if (!IsValid(Mesh))
		{
			continue;
		}

		FCombatAnimationScheduleContext Context;
		Context.Mesh = Mesh;
		Context.Animation = MontageToPlay;
		Context.Ability = Ability;
		Context.Avatar = Avatar;
		Context.Duration = EndTime - BeginTime;
		Context.ElapsedTime = 0.f;
		Context.SchedulerExecutionId = SchedulerExecutionId;

		const bool bAccepted = ICombatAnimationScheduledNotifyInterface::Execute_AcknowledgeScheduledExecution(NotifyObject, Context);
		if (!bAccepted)
		{
			continue;
		}

		FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies.AddDefaulted_GetRef();
		Scheduled.NotifyObject = NotifyObject;
		Scheduled.Mesh = Mesh;
		Scheduled.BeginTime = BeginTime;
		Scheduled.EndTime = EndTime;
	}

	// Sort notifies by their start time, so we can get them in order.
	Timeline.ScheduledNotifies.Sort([](const FCombatScheduledNotify& A, const FCombatScheduledNotify& B)
		{ return A.BeginTime < B.BeginTime; });

	RuntimeState.ActiveTimeline = MoveTemp(Timeline);
	RuntimeState.ActiveNotifyIndexes.Reset();
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::AdvanceTimeline(const float DeltaTime)
{
	if (!bTimelineActive || !RuntimeState.ActiveTimeline.IsSet())
	{
		return;
	}

	FCombatAnimationSectionTimeline& Timeline = RuntimeState.ActiveTimeline.GetValue();
	float MontagePosition = 0.f;
	FName CurrentSection = NAME_None;

	const UAnimInstance* AnimInstance = GetCombatAnimInstance();
	if (IsValid(AnimInstance))
	{
		MontagePosition = AnimInstance->Montage_GetPosition(MontageToPlay);
		CurrentSection = AnimInstance->Montage_GetCurrentSection(MontageToPlay);
	}

	const float PlayRate = GetPlayRate();
	if (PlayRate <= 0.f)
	{
		return;
	}

	// Detect natural section change (loop or jump).
	if (Timeline.SectionName != NAME_None && CurrentSection != Timeline.SectionName)
	{
		CloseActiveNotifies(true);
		CreateTimelineFromSection(CurrentSection);
		PreviousMontagePosition = MontagePosition;
		return;
	}
	
	// Detect loop restart (position wrapped).
	if (MontagePosition < PreviousMontagePosition)
	{
		CloseActiveNotifies(true);
		CreateTimelineFromSection(CurrentSection);
		PreviousMontagePosition = MontagePosition;
		return;
	}
	
	UE_LOG(LogNinjaCombatAbility, VeryVerbose, TEXT("MontagePos: %.4f | SectionStart: %.4f | PlayRate: %.4f | Section: %s"),
		MontagePosition, Timeline.SectionStartMontageTime, PlayRate, *CurrentSection.ToString());	
	
	TimelineElapsedTime = (MontagePosition - Timeline.SectionStartMontageTime) / PlayRate;
	TimelineElapsedTime = FMath::Max(TimelineElapsedTime, 0.f);

	// Handle Notify Begin (notifies and states).
	for (int32 Index = 0; Index < Timeline.ScheduledNotifies.Num(); ++Index)
	{
		FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies[Index];
		if (Scheduled.bBeginFired)
		{
			continue;
		}

		if (TimelineElapsedTime < Scheduled.BeginTime)
		{
			break;
		}

		UObject* NotifyObject = Scheduled.NotifyObject.Get();
		Scheduled.bBeginFired = true;

		if (!NotifyObject)
		{
			Scheduled.bEndFired = true;
			continue;
		}

		if (!Scheduled.Mesh.IsValid())
		{
			Scheduled.bEndFired = true;
			continue;
		}

		const FCombatAnimationScheduleContext Context = MakeContext(Scheduled, 0.f);
		ICombatAnimationScheduledNotifyInterface::Execute_OnScheduledBegin(NotifyObject, Context);
		if (Scheduled.EndTime > Scheduled.BeginTime)
		{
			RuntimeState.ActiveNotifyIndexes.Add(Index);
		}
	}

	// Handle Tick (for states) and end phases.
	ForEachActiveNotify([this, DeltaTime](FCombatScheduledNotify& Scheduled, UObject* NotifyObject)
	{
		if (!Scheduled.Mesh.IsValid())
		{
			Scheduled.bEndFired = true;
			return false;
		}

		const float Elapsed = TimelineElapsedTime - Scheduled.BeginTime;
		if (TimelineElapsedTime >= Scheduled.EndTime)
		{
			const FCombatAnimationScheduleContext Context = MakeContext(Scheduled, Scheduled.EndTime - Scheduled.BeginTime);
			ICombatAnimationScheduledNotifyInterface::Execute_OnScheduledEnd(NotifyObject, Context, false);

			Scheduled.bEndFired = true;
			return false;
		}

		const FCombatAnimationScheduleContext Context = MakeContext(Scheduled, Elapsed);
		ICombatAnimationScheduledNotifyInterface::Execute_OnScheduledTick(NotifyObject, Context, DeltaTime);
		return true;
	});

	// The timeline has finished. Mark it as such.
	if (TimelineElapsedTime >= Timeline.SectionDuration)
	{
		bTimelineActive = false;
	}
	
	PreviousMontagePosition = MontagePosition;
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::TruncateTimelineAt(float CutTime)
{
	if (!RuntimeState.ActiveTimeline.IsSet())
	{
		return;
	}

	FCombatAnimationSectionTimeline& Timeline = RuntimeState.ActiveTimeline.GetValue();
	Timeline.ScheduledNotifies.RemoveAll([CutTime](const FCombatScheduledNotify& Notify)
	{
		return Notify.BeginTime >= CutTime;
	});

	// Also clean active indexes.
	RuntimeState.ActiveNotifyIndexes.RemoveAll([&Timeline](const int32 Index)
	{
		return !Timeline.ScheduledNotifies.IsValidIndex(Index);
	});
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::AppendTimelineFromMontageTime(const float MontageStartTime, const float SchedulerStartTime)
{
	check(MontageToPlay);
	check(RuntimeState.ActiveTimeline.IsSet());

	const float PlayRate = GetPlayRate();
	if (PlayRate <= 0.f)
	{
		return;
	}

	FCombatAnimationSectionTimeline& Timeline = RuntimeState.ActiveTimeline.GetValue();
	AActor* Avatar = GetAvatarActor();
	USkeletalMeshComponent* Mesh = ResolveCombatMesh(Avatar);

	for (const FAnimNotifyEvent& NotifyEvent : MontageToPlay->Notifies)
	{
		if (NotifyEvent.GetTriggerTime() < MontageStartTime)
		{
			continue;
		}
		
		UObject* NotifyObject = NotifyEvent.Notify;
		if (!IsValid(NotifyObject))
		{
			NotifyObject = NotifyEvent.NotifyStateClass;
			if (!IsValid(NotifyObject))
			{
				continue;	
			}
		}

		if (!NotifyObject->Implements<UCombatAnimationScheduledNotifyInterface>())
		{
			continue;
		}

		const float NotifyTime = NotifyEvent.GetTriggerTime();
		if (NotifyTime < MontageStartTime)
		{
			continue;
		}

		const float BeginTime =
			SchedulerStartTime + (NotifyTime - MontageStartTime) / PlayRate;

		float EndTime = BeginTime;
		if (NotifyEvent.NotifyStateClass)
		{
			EndTime += NotifyEvent.GetDuration() / PlayRate;
		}

		if (!IsValid(Mesh))
		{
			continue;
		}

		FCombatAnimationScheduleContext Context;
		Context.Mesh = Mesh;
		Context.Animation = MontageToPlay;
		Context.Ability = Ability;
		Context.Avatar = Avatar;
		Context.Duration = EndTime - BeginTime;
		Context.ElapsedTime = 0.f;
		Context.SchedulerExecutionId = SchedulerExecutionId;

		if (!ICombatAnimationScheduledNotifyInterface::Execute_AcknowledgeScheduledExecution(
				NotifyObject, Context))
		{
			continue;
		}

		FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies.AddDefaulted_GetRef();
		Scheduled.NotifyObject = NotifyObject;
		Scheduled.Mesh = Mesh;
		Scheduled.BeginTime = BeginTime;
		Scheduled.EndTime = EndTime;
	}

	Timeline.ScheduledNotifies.Sort([](const FCombatScheduledNotify& A, const FCombatScheduledNotify& B)
	{
		return A.BeginTime < B.BeginTime;
	});
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::HandleGameplayAbilityCancelled()
{
	CancelTimeline();
	Super::HandleGameplayAbilityCancelled();
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::MoveToSection(const FName SectionName)
{
	if (!MontageToPlay)
	{
		Super::MoveToSection(SectionName);
		return;
	}

	const int32 SectionIndex = MontageToPlay->GetSectionIndex(SectionName);
	if (SectionIndex == INDEX_NONE)
	{
		Super::MoveToSection(SectionName);
		return;
	}

	float SectionStartTime, SectionEndTime;
	MontageToPlay->GetSectionStartAndEndTime(SectionIndex, SectionStartTime, SectionEndTime);

	// Here we'll perform our timeline surgery.
	const float CutTime = TimelineElapsedTime;
	TruncateTimelineAt(CutTime);
	AppendTimelineFromMontageTime(SectionStartTime, CutTime);

	Super::MoveToSection(SectionName);
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::SetNextSection(const FName CurrentSectionName, const FName NextSectionName)
{
	if (!MontageToPlay)
	{
		Super::SetNextSection(CurrentSectionName, NextSectionName);
		return;
	}

	const int32 CurrentIndex = MontageToPlay->GetSectionIndex(CurrentSectionName);
	const int32 NextIndex = MontageToPlay->GetSectionIndex(NextSectionName);
	if (CurrentIndex == INDEX_NONE || NextIndex == INDEX_NONE)
	{
		Super::SetNextSection(CurrentSectionName, NextSectionName);
		return;
	}

	float CurrentStart, CurrentEnd;
	MontageToPlay->GetSectionStartAndEndTime(CurrentIndex, CurrentStart, CurrentEnd);

	// How much of the current section remains?
	const float PlayRate = GetPlayRate();
	float CurrentMontageTime = CurrentStart;
	
	const UAnimInstance* AnimInstance = GetCombatAnimInstance();
	if (IsValid(AnimInstance))
	{
		CurrentMontageTime = AnimInstance->Montage_GetPosition(MontageToPlay);
	}

	const float RemainingSectionTime = FMath::Max(CurrentEnd - CurrentMontageTime, 0.f) / PlayRate;
	const float NextSchedulerTime = TimelineElapsedTime + RemainingSectionTime;

	// Timeline "surgery", considering current and next sections.
	TruncateTimelineAt(TimelineElapsedTime);

	float NextStart, NextEnd;
	MontageToPlay->GetSectionStartAndEndTime(NextIndex, NextStart, NextEnd);
	AppendTimelineFromMontageTime(NextStart, NextSchedulerTime);

	Super::SetNextSection(CurrentSectionName, NextSectionName);
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::CloseActiveNotifies(const bool bWasCancelled)
{
	if (!RuntimeState.ActiveTimeline.IsSet())
	{
		return;
	}

	FCombatAnimationSectionTimeline& Timeline = RuntimeState.ActiveTimeline.GetValue();

	const TArray<int32> ActiveIndexesCopy = RuntimeState.ActiveNotifyIndexes;
	for (const int32 Index : ActiveIndexesCopy)
	{
		if (!Timeline.ScheduledNotifies.IsValidIndex(Index))
		{
			continue;
		}

		FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies[Index];
		if (Scheduled.bEndFired)
		{
			continue;
		}

		UObject* NotifyObject = Scheduled.NotifyObject.Get();
		if (!NotifyObject)
		{
			continue;
		}

		if (!Scheduled.Mesh.IsValid())
		{
			Scheduled.bEndFired = true;
			continue;
		}

		const float ElapsedTime = FMath::Max(TimelineElapsedTime - Scheduled.BeginTime, 0.f);
		const FCombatAnimationScheduleContext Context = MakeContext(Scheduled, ElapsedTime);
		ICombatAnimationScheduledNotifyInterface::Execute_OnScheduledEnd(NotifyObject, Context, bWasCancelled);
		Scheduled.bEndFired = true;
	}

	RuntimeState.ActiveNotifyIndexes.Reset();
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::CancelTimeline()
{
	if (!RuntimeState.ActiveTimeline.IsSet())
	{
		return;
	}

	FCombatAnimationSectionTimeline& Timeline = RuntimeState.ActiveTimeline.GetValue();

	const TArray<int32> ActiveIndexesCopy = RuntimeState.ActiveNotifyIndexes;
	for (const int32 Index : ActiveIndexesCopy)
	{
		if (!Timeline.ScheduledNotifies.IsValidIndex(Index))
		{
			continue;
		}

		FCombatScheduledNotify& Scheduled = Timeline.ScheduledNotifies[Index];
		if (Scheduled.bEndFired)
		{
			continue;
		}

		UObject* NotifyObject = Scheduled.NotifyObject.Get();
		if (!NotifyObject)
		{
			Scheduled.bEndFired = true;
			continue;
		}

		if (!Scheduled.Mesh.IsValid())
		{
			Scheduled.bEndFired = true;
			continue;
		}

		const float ElapsedTime = FMath::Max(TimelineElapsedTime - Scheduled.BeginTime, 0.f);
		const FCombatAnimationScheduleContext Context = MakeContext(Scheduled, ElapsedTime);

		ICombatAnimationScheduledNotifyInterface::Execute_OnScheduledEnd(NotifyObject, Context, true);
		Scheduled.bEndFired = true;
	}

	RuntimeState.Reset();
	bTimelineActive = false;
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::OnDestroy(const bool bInOwnerFinished)
{
	CancelTimeline();
	Super::OnDestroy(bInOwnerFinished);
}

void UAbilityTask_PlayCombatAnimationWithScheduledEvents::ExternalCancel()
{
	CancelTimeline();
	Super::ExternalCancel();
}

FCombatAnimationScheduleContext UAbilityTask_PlayCombatAnimationWithScheduledEvents::MakeContext(
	const FCombatScheduledNotify& Scheduled, const float ElapsedSinceBegin) const
{
	FCombatAnimationScheduleContext Context;
	Context.Mesh = Scheduled.Mesh.Get();
	Context.Animation = MontageToPlay;
	Context.Ability = Ability;
	Context.Avatar = GetAvatarActor();
	Context.Duration = Scheduled.EndTime - Scheduled.BeginTime;
	Context.ElapsedTime = ElapsedSinceBegin;
	Context.SchedulerExecutionId = SchedulerExecutionId;
	return Context;
}

USkeletalMeshComponent* UAbilityTask_PlayCombatAnimationWithScheduledEvents::ResolveCombatMesh(const AActor* Avatar)
{
	if (!IsValid(Avatar))
	{
		return nullptr;
	}

	if (Avatar->Implements<UCombatSystemInterface>())
	{
		return ICombatSystemInterface::Execute_GetCombatMesh(Avatar);
	}

	if (const ACharacter* Character = Cast<ACharacter>(Avatar))
	{
		return Character->GetMesh();
	}

	return Avatar->FindComponentByClass<USkeletalMeshComponent>();
}