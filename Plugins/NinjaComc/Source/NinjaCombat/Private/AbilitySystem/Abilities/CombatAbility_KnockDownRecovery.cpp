// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_KnockDownRecovery.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/Effects/CombatEffect_RecoverFromKnockDown.h"

UCombatAbility_KnockDownRecovery::UCombatAbility_KnockDownRecovery(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	RecoveryEffectClass = UCombatEffect_RecoverFromKnockDown::StaticClass();
	
	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_KnockDownRecovery);
	SetInitialTags(InitialTags);		
	
	FAbilityTriggerData KnockedDownTrigger;
	KnockedDownTrigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	KnockedDownTrigger.TriggerTag = Tag_Combat_Event_RecoverFromKnockDown;
	AbilityTriggers.Add(KnockedDownTrigger);
}

bool UCombatAbility_KnockDownRecovery::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)
		&& RecoveryEffectClass != nullptr	
		&& IsKnockedDown();
}

bool UCombatAbility_KnockDownRecovery::IsKnockedDown() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(AbilitySystemComponent))
	{
		return false;
	}
	
	return AbilitySystemComponent->HasMatchingGameplayTag(Tag_Combat_State_KnockedDown);	
}

void UCombatAbility_KnockDownRecovery::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	if (!TriggerEventData || !IsValid(TriggerEventData->Instigator))
	{
		UE_LOG(LogNinjaCombatKnockDown, Warning, TEXT("This ability is meant to be activated via a Gameplay Event, with an instigator."));
		K2_CancelAbility();
		return;
	}

	if (!K2_CheckAbilityCost() || !K2_CheckAbilityCost())
	{
		UE_LOG(LogNinjaCombatKnockDown, Warning, TEXT("Commit requirements not met for the knock down recovery."));
		K2_CancelAbility();
		return;
	}
	
	const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(RecoveryEffectClass, GetAbilityLevel());
	if (!SpecHandle.IsValid())
	{
		K2_CancelAbility();
		return;
	}
	
	AActor* Myself = GetAvatarActorFromActorInfo();
	AActor* EffectCauser = const_cast<AActor*>(TriggerEventData->Instigator.Get());
	
	SpecHandle.Data.Get()->GetContext().AddInstigator(Myself, EffectCauser);
	TryAddOptionalActors(SpecHandle, TriggerEventData);
	
	const FActiveGameplayEffectHandle ActiveHandle = K2_ApplyGameplayEffectSpecToOwner(SpecHandle);
	if (!ActiveHandle.WasSuccessfullyApplied())
	{
		K2_CancelAbility();
		return;
	}
	
	// This will effectively commit the ability and start the animation.
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UCombatAbility_KnockDownRecovery::TryAddOptionalActors(const FGameplayEffectSpecHandle& SpecHandle, const FGameplayEventData* TriggerEventData)
{
	if (!TriggerEventData)
	{
		return;
	}

	TArray<TWeakObjectPtr<AActor>> AdditionalActors;
	AdditionalActors.Reserve(2);
	
	auto TryAdd = [](const UObject* OptionalObject, TArray<TWeakObjectPtr<AActor>>& Array)
	{
		if (IsValid(OptionalObject) && OptionalObject->IsA<AActor>())
		{
			const AActor* ConstActor = Cast<AActor>(OptionalObject);
			AActor* NonConstActor = const_cast<AActor*>(ConstActor);
			Array.Add(NonConstActor);
		}
	};
	
	TryAdd(TriggerEventData->OptionalObject, AdditionalActors);
	TryAdd(TriggerEventData->OptionalObject2, AdditionalActors);
	
	SpecHandle.Data.Get()->GetContext().AddActors(AdditionalActors);
}
