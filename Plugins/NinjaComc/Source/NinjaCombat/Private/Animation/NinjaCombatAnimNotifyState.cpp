// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/NinjaCombatAnimNotifyState.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"

UNinjaCombatAnimNotifyState::UNinjaCombatAnimNotifyState()
{
	bExpired = false;
	PlayRate = 1.f;
	ElapsedTime = 0.f;
	NotifyDuration = 0.f;
	EffectiveDuration = 0.f;
	
#if WITH_EDITORONLY_DATA
	// Ninja Bear Green! :D
	NotifyColor = FColor(211, 221, 197);
#endif	
}

void UNinjaCombatAnimNotifyState::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (bIsExternallyScheduled)
	{
		return;
	}
	
	bExpired = false;
	ElapsedTime = 0.f;

	NotifyDuration = TotalDuration;
	PlayRate = GetActualPlayRate(MeshComp->GetOwner(), Animation);
	EffectiveDuration = NotifyDuration / PlayRate;	
	
	const FCombatAnimationScheduleContext Context = FCombatAnimationScheduleContext::MakeFromNotifyState(MeshComp, Animation, TotalDuration, 0.f);
	Execute_OnScheduledBegin(this, Context);
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
}

void UNinjaCombatAnimNotifyState::NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const float FrameDeltaTime, const FAnimNotifyEventReference& EventReference)
{
	if (bIsExternallyScheduled)
	{
		return;
	}
	
	const FCombatAnimationScheduleContext Context = FCombatAnimationScheduleContext::MakeFromNotifyState(MeshComp, Animation, EffectiveDuration, ElapsedTime);
	Execute_OnScheduledTick(this, Context, FrameDeltaTime);
	Super::NotifyTick(MeshComp, Animation, FrameDeltaTime, EventReference);
}

void UNinjaCombatAnimNotifyState::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	if (bIsExternallyScheduled)
	{
		return;
	}
	
	if (!bExpired)
	{
		HandleTimeExpired(MeshComp, Animation);
		bExpired = true;
	}
	
	const FCombatAnimationScheduleContext Context = FCombatAnimationScheduleContext::MakeFromNotifyState(MeshComp, Animation, EffectiveDuration, ElapsedTime);
	Execute_OnScheduledEnd(this, Context, false);
	Super::NotifyEnd(MeshComp, Animation, EventReference);
}

bool UNinjaCombatAnimNotifyState::AcknowledgeScheduledExecution_Implementation(const FCombatAnimationScheduleContext& Context)
{
	if (bEnableExternalScheduling)
	{
		bIsExternallyScheduled = true;
		return true;	
	}
	return false;
}

void UNinjaCombatAnimNotifyState::OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context)
{
	bExpired = false;
	ElapsedTime = 0.f;

	// Duration is known to the scheduler, but this class still needs it.
	NotifyDuration = Context.Duration;
	PlayRate = 1.f;
	EffectiveDuration = NotifyDuration;
}

void UNinjaCombatAnimNotifyState::OnScheduledTick_Implementation(const FCombatAnimationScheduleContext& Context, const float DeltaTime)
{
	if (bExpired)
	{
		return;
	}

	ElapsedTime += DeltaTime;
	if (ElapsedTime > EffectiveDuration)
	{
		bExpired = true;
		HandleTimeExpired(Context.Mesh, Context.Animation);
	}
}

void UNinjaCombatAnimNotifyState::OnScheduledEnd_Implementation(const FCombatAnimationScheduleContext& Context, bool bWasCancelled)
{
	if (!bExpired)
	{
		HandleTimeExpired(Context.Mesh, Context.Animation);
		bExpired = true;
	}
}

UAbilitySystemComponent* UNinjaCombatAnimNotifyState::GetAbilitySystemComponent(const AActor* Owner)
{
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Owner);
}

float UNinjaCombatAnimNotifyState::GetActualPlayRate(AActor* Owner, const UAnimSequenceBase* Animation) const
{
	if (!IsValid(Owner) || !IsValid(Animation))
	{
		return 1.f;
	}

	const float AnimationPlayRate = Animation->RateScale;
	
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent(Owner);
	if (!IsValid(AbilitySystemComponent) || AbilitySystemComponent->GetCurrentMontage() != Animation)
	{
		return AnimationPlayRate;
	}
	
	const TWeakObjectPtr<UAnimInstance> AnimInstancePtr = AbilitySystemComponent->AbilityActorInfo->AnimInstance;
	if (!AnimInstancePtr.IsValid() || !AnimInstancePtr->IsValidLowLevelFast())
	{
		return AnimationPlayRate;
	}
	
	const UAnimMontage* CurrentMontage = AbilitySystemComponent->GetCurrentMontage();
	return AnimInstancePtr->Montage_GetEffectivePlayRate(CurrentMontage);
}

void UNinjaCombatAnimNotifyState::HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
}

#if WITH_EDITOR
bool UNinjaCombatAnimNotifyState::CanBePlaced(UAnimSequenceBase* Animation) const
{
	return IsValid(Animation) && Animation->IsA(UAnimMontage::StaticClass());
}
#endif