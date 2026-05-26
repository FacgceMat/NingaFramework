// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_KnockDown.h"

#include "NinjaCombatTags.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayTag.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "AbilitySystem/Effects/CombatEffect_Dead.h"
#include "AbilitySystem/Effects/CombatEffect_KnockedDown.h"

UCombatAbility_KnockDown::UCombatAbility_KnockDown(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bMatchAnimationEnd = false;
	KnockedDownDuration = 0.f;
	
	DurationAttribute = UNinjaCombatAttributeSet::GetKnockDownDurationAttribute();
	KnockedDownStateEffectClass = UCombatEffect_KnockedDown::StaticClass();
	DeadEffectClass = UCombatEffect_Dead::StaticClass();
	
	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_KnockDown);
	SetInitialTags(InitialTags);	
	
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Attack);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Block);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Cast);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Combo);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Evade);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_HitReaction);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Opportunity);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_Stagger);
	CancelAbilitiesWithTag.AddTag(Tag_Combat_Ability_TargetLock);
	
	InstigatorTagsFilter.AddTag(Tag_Combat_Effect_Damage);
	
	FAbilityTriggerData KnockedDownTrigger;
	KnockedDownTrigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	KnockedDownTrigger.TriggerTag = Tag_Combat_Event_KnockedDown;
	AbilityTriggers.Add(KnockedDownTrigger);	
}

bool UCombatAbility_KnockDown::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)
		&& KnockedDownStateEffectClass != nullptr	
		&& IsAlreadyKnockedDown() == false;
}

bool UCombatAbility_KnockDown::IsAlreadyKnockedDown() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(AbilitySystemComponent))
	{
		return false;
	}
	
	return AbilitySystemComponent->HasMatchingGameplayTag(Tag_Combat_State_KnockedDown);
}

void UCombatAbility_KnockDown::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	ExecuteBlueprintActivation(TriggerEventData);
	
	if (!TriggerEventData)
	{
		K2_CancelAbility();
		return;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(AbilitySystemComponent))
	{
		K2_CancelAbility();
		return;
	}
	
	bool bFound = false;
	KnockedDownDuration = AbilitySystemComponent->GetGameplayAttributeValue(DurationAttribute, bFound);
	if (!bFound || KnockedDownDuration <= 0.f)
	{
		K2_CancelAbility();
		return;
	}
	
	if (TriggerEventData->EventTag == Tag_Combat_Event_KnockedDown)
	{
		CollectContext(*TriggerEventData);
		PlayAnimationMontage();
	}
	else
	{
		K2_CancelAbility();
	}
}

void UCombatAbility_KnockDown::OnAnimationStarted_Implementation()
{
	Super::OnAnimationStarted_Implementation();
	
	check(KnockedDownStateEffectClass);
	KnockedDownStateHandle = BP_ApplyGameplayEffectToOwner(KnockedDownStateEffectClass);
	
	WaitForDurationTask = UAbilityTask_WaitDelay::WaitDelay(this, KnockedDownDuration);
	WaitForDurationTask->OnFinish.AddUniqueDynamic(this, &ThisClass::HandleKnockDownDurationEnded);
	WaitForDurationTask->ReadyForActivation();
		
	KnockedDownTagRemovedTask = UAbilityTask_WaitGameplayTagRemoved::WaitGameplayTagRemove(this, Tag_Combat_State_KnockedDown);
	KnockedDownTagRemovedTask->Removed.AddUniqueDynamic(this, &ThisClass::HandleKnockedDownTagRemoved);
	KnockedDownTagRemovedTask->ReadyForActivation();
	
	GiveUpEventTask = UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(this, Tag_Combat_Event_GiveUp);
	GiveUpEventTask->EventReceived.AddUniqueDynamic(this, &ThisClass::HandleGiveUpEvent);
	GiveUpEventTask->ReadyForActivation();
}

void UCombatAbility_KnockDown::ApplyDeathEffect()
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (IsValid(AbilitySystemComponent))
	{
		check(DeadEffectClass);
		BP_ApplyGameplayEffectToOwner(DeadEffectClass);
	}
}

void UCombatAbility_KnockDown::RemoveKnockedDownStateEffect()
{
	if (KnockedDownStateHandle.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(KnockedDownStateHandle);
		KnockedDownStateHandle.Invalidate();
	}	
}

void UCombatAbility_KnockDown::HandleKnockDownDurationEnded_Implementation()
{
	ApplyDeathEffect();
	K2_EndAbility();
}

void UCombatAbility_KnockDown::HandleKnockedDownTagRemoved_Implementation()
{
	K2_EndAbility();
}

void UCombatAbility_KnockDown::HandleGiveUpEvent_Implementation(const FGameplayEventData Payload)
{
	if (Payload.EventTag == Tag_Combat_Event_GiveUp)
	{
		ApplyDeathEffect();
		K2_EndAbility();
	}
}

void UCombatAbility_KnockDown::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	FinishLatentTasks({ WaitForDurationTask, KnockedDownTagRemovedTask, GiveUpEventTask });
	RemoveKnockedDownStateEffect();
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
