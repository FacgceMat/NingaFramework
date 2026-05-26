// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/NinjaCombatAnimNotify.h"

#include "Animation/AnimMontage.h"

UNinjaCombatAnimNotify::UNinjaCombatAnimNotify()
{
#if WITH_EDITORONLY_DATA
	// Ninja Bear Green! :D
	NotifyColor = FColor(211, 221, 197);
#endif		
}

void UNinjaCombatAnimNotify::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (bIsExternallyScheduled)
	{
		return;
	}

	const FCombatAnimationScheduleContext Context = FCombatAnimationScheduleContext::MakeFromNotify(MeshComp, Animation);
	ExecuteNotify(Context);
	Super::Notify(MeshComp, Animation, EventReference);
}

bool UNinjaCombatAnimNotify::AcknowledgeScheduledExecution_Implementation(const FCombatAnimationScheduleContext& Context)
{
	if (!bEnableExternalScheduling)
	{
		return false;
	}

	if (LastScheduledExecutionId == Context.SchedulerExecutionId)
	{
		return true;
	}

	LastScheduledExecutionId = Context.SchedulerExecutionId;
	bIsExternallyScheduled = true;
	return true;
}

void UNinjaCombatAnimNotify::OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context)
{
	ExecuteNotify(Context);
}

void UNinjaCombatAnimNotify::ExecuteNotify_Implementation(const FCombatAnimationScheduleContext& Context) const
{
	// Empty by default, but this is where the logic can go, if this notify wants to
	// support the scheduling system, or even run its own logic when opting-out.
	//
	// Here you can also determine if you are running from a scheduled execution, by
	// checking the value from "bIsExternallyScheduled".	
}

#if WITH_EDITOR
bool UNinjaCombatAnimNotify::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return IsValid(Animation) && Animation->IsA(UAnimMontage::StaticClass());
}
#endif