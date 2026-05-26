// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/NinjaCombatAnimationAbility.h"

#include "NinjaCombatFunctionLibrary.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Providers/NinjaCombatAnimationProvider.h"
#include "AbilitySystem/Tasks/AbilityTask_PlayCombatAnimation.h"
#include "AbilitySystem/Tasks/AbilityTask_PlayCombatAnimationWithScheduledEvents.h"
#include "Animation/AnimMontage.h"

FName UNinjaCombatAnimationAbility::AnimationProviderName = TEXT("AnimationProvider");

UNinjaCombatAnimationAbility::UNinjaCombatAnimationAbility(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bPlayMontageWhenActivated = true;
	bMatchAnimationEnd = true;
	bCommitAbilityBeforePlayingAnimation = true;
	bStopAnimationWhenAbilityEnds = true;
	
	AnimationTaskClass = UAbilityTask_PlayCombatAnimationWithScheduledEvents::StaticClass();
	AnimationProvider = CreateOptionalDefaultSubobject<UNinjaCombatAnimationProvider>(AnimationProviderName);
}

void UNinjaCombatAnimationAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);

	if (ShouldCommitAbilityBeforePlayingAnimation() && !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		K2_CancelAbility();
	}
	else if (!ShouldCommitAbilityBeforePlayingAnimation() && (!K2_CheckAbilityCost() || !K2_CheckAbilityCooldown()))
	{
		K2_CancelAbility();
	}

	if (bPlayMontageWhenActivated)
	{
		PlayAnimationMontage();	
	}
}

void UNinjaCombatAnimationAbility::HandleEventReceived_Implementation(FGameplayEventData Payload)
{
	Super::HandleEventReceived_Implementation(Payload);
}

void UNinjaCombatAnimationAbility::PlayAnimationMontage()
{
	SetupAndPlayAnimation();
}

bool UNinjaCombatAnimationAbility::HasSection(const FName SectionName) const
{
	if (SectionName == NAME_None)
	{
		return false;
	}
	
	if (!IsValid(AnimationTask) || !AnimationTask->IsA<UAbilityTask_PlayCombatAnimation>())
	{
		return false;
	}

	const UAbilityTask_PlayCombatAnimation* MontageAnimationTask = Cast<UAbilityTask_PlayCombatAnimation>(AnimationTask);
	return MontageAnimationTask->HasSection(SectionName);
}

void UNinjaCombatAnimationAbility::MoveToSection(const FName SectionName) const
{
	if (SectionName == NAME_None)
	{
		return;
	}
	
	if (IsValid(AnimationTask) && AnimationTask->IsA<UAbilityTask_PlayCombatAnimation>())
	{
		UAbilityTask_PlayCombatAnimation* MontageAnimationTask = Cast<UAbilityTask_PlayCombatAnimation>(AnimationTask);
		if (HasSection(SectionName))
		{
			MontageAnimationTask->MoveToSection(SectionName);	
		}
	}
}

void UNinjaCombatAnimationAbility::SetNextSection(const FName CurrentName, const FName NextName) const
{
	if (CurrentName == NAME_None || NextName == NAME_None)
	{
		return;
	}
	
	if (IsValid(AnimationTask) && AnimationTask->IsA<UAbilityTask_PlayCombatAnimation>())
	{
		UAbilityTask_PlayCombatAnimation* MontageAnimationTask = Cast<UAbilityTask_PlayCombatAnimation>(AnimationTask);
		MontageAnimationTask->SetNextSection(CurrentName, NextName);	
	}	
}

void UNinjaCombatAnimationAbility::SetMontagePlayRate(const float PlayRate)
{
	if (IsValid(AnimationTask) && AnimationTask->IsA<UAbilityTask_PlayCombatAnimation>())
	{
		UAbilityTask_PlayCombatAnimation* MontageAnimationTask = Cast<UAbilityTask_PlayCombatAnimation>(AnimationTask);
		MontageAnimationTask->SetPlayRate(PlayRate);	
	}
}

void UNinjaCombatAnimationAbility::ResetMontagePlayRate()
{
	if (IsValid(AnimationTask) && AnimationTask->IsA<UAbilityTask_PlayCombatAnimation>())
	{
		const UAbilityTask_PlayCombatAnimation* MontageAnimationTask = Cast<UAbilityTask_PlayCombatAnimation>(AnimationTask);
		MontageAnimationTask->ResetPlayRate();
	}
}

void UNinjaCombatAnimationAbility::SetupAndPlayAnimation_Implementation()
{
	AnimationTask = InitializeAnimationTask();
	if (IsValid(AnimationTask) && AnimationTask->Implements<UCombatAnimationTaskInterface>())
	{
		FCombatAnimationEventDelegate ReadyDelegate;
		ReadyDelegate.BindDynamic(this, &ThisClass::OnAnimationReady);
		
		FCombatAnimationEventDelegate StartedDelegate;
		StartedDelegate.BindDynamic(this, &ThisClass::OnAnimationStarted);
		
		FCombatAnimationEventDelegate BlendInDelegate;
		BlendInDelegate.BindDynamic(this, &ThisClass::OnAnimationBlendedIn);		
		
		FCombatAnimationEventDelegate CompletedDelegate;
		CompletedDelegate.BindDynamic(this, &ThisClass::OnAnimationFinished);
		
		FCombatAnimationEventDelegate CancelledDelegate;
		CancelledDelegate.BindDynamic(this, &ThisClass::OnAnimationCancelled);

		ICombatAnimationTaskInterface::Execute_BindToAnimationReady(AnimationTask, ReadyDelegate);
		ICombatAnimationTaskInterface::Execute_BindToAnimationStarted(AnimationTask, StartedDelegate);
		ICombatAnimationTaskInterface::Execute_BindToAnimationBlendIn(AnimationTask, BlendInDelegate);
		ICombatAnimationTaskInterface::Execute_BindToAnimationCompleted(AnimationTask, CompletedDelegate);
		ICombatAnimationTaskInterface::Execute_BindToAnimationBlendOut(AnimationTask, CompletedDelegate);
		ICombatAnimationTaskInterface::Execute_BindToAnimationCancelled(AnimationTask, CancelledDelegate);
		ICombatAnimationTaskInterface::Execute_BindToAnimationInterrupted(AnimationTask, CancelledDelegate);
		
		AnimationTask->ReadyForActivation();
	}
	else
	{
		K2_CancelAbility();
	}
}

FName UNinjaCombatAnimationAbility::GetSectionName()
{
	check(IsValid(AnimationProvider));
	return AnimationProvider->GetSectionName(this);
}

float UNinjaCombatAnimationAbility::GetPlayRate()
{
	check(IsValid(AnimationProvider));
	return AnimationProvider->GetPlayRate(this);
}

float UNinjaCombatAnimationAbility::GetRootMotionScale()
{
	check(IsValid(AnimationProvider));
	return AnimationProvider->GetRootMotionScale(this);
}

UAbilityTask* UNinjaCombatAnimationAbility::InitializeAnimationTask_Implementation()
{
	if (IsValid(AnimationProvider))
	{
		UAnimMontage* Montage = AnimationProvider->GetMontageToPlay(this);
		const FName SectionName = GetSectionName();
		const float PlayRate = GetPlayRate();
		const float RootMotionScale = GetRootMotionScale();
	
		if (IsValid(Montage))
		{
			static const FName TaskInstanceName = TEXT("PlayMontage");
			static constexpr float StartTimeSeconds = 0.f;
			static constexpr bool bAllowInterruptAfterBlendOut = false;
			
			UAbilityTask* Task = UAbilityTask_PlayCombatAnimation::CreatePlayCombatAnimationProxy(this, TaskInstanceName, Montage, PlayRate, SectionName, bStopAnimationWhenAbilityEnds, RootMotionScale, StartTimeSeconds, bAllowInterruptAfterBlendOut, AnimationTaskClass);
			return Task;
		}
	}

	return nullptr;
}

bool UNinjaCombatAnimationAbility::ShouldCommitAbilityBeforePlayingAnimation() const
{
	return bCommitAbilityBeforePlayingAnimation;
}

void UNinjaCombatAnimationAbility::OnAnimationFinished_Implementation()
{
	if (bMatchAnimationEnd)
	{
		K2_EndAbility();	
	}
}

void UNinjaCombatAnimationAbility::OnAnimationCancelled_Implementation()
{
	if (bMatchAnimationEnd)
	{
		K2_CancelAbility();	
	}
}

void UNinjaCombatAnimationAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	FinishLatentTask(AnimationTask);
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
