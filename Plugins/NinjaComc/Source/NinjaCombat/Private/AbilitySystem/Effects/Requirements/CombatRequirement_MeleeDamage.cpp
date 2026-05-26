// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Requirements/CombatRequirement_MeleeDamage.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"

UCombatRequirement_MeleeDamage::UCombatRequirement_MeleeDamage(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

bool UCombatRequirement_MeleeDamage::CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect, const FGameplayEffectSpec& Spec, UAbilitySystemComponent* TargetASC) const
{
	checkf(TargetASC, TEXT("Sanity Check: Unexpectedly encountered a null ASC"));
	
	const UAbilitySystemComponent* InstigatorASC = Spec.GetEffectContext().GetInstigatorAbilitySystemComponent();

	// The target ASC is invulnerable to the instigator ASC (or in general).
	if (IsInvulnerable(InstigatorASC, TargetASC))
	{
		return false;
	}

	// The target ASC is executing a parry attack and the instigator can be parried.
	if (IsParrying(InstigatorASC, TargetASC))
	{
		return false;
	}
	
	return true;
}

bool UCombatRequirement_MeleeDamage::IsInvulnerable(const UAbilitySystemComponent* InstigatorASC, const UAbilitySystemComponent* TargetASC) const
{
	return TargetASC->HasMatchingGameplayTag(Tag_Combat_State_Invulnerable);
}

bool UCombatRequirement_MeleeDamage::IsParrying(const UAbilitySystemComponent* InstigatorASC, const UAbilitySystemComponent* TargetASC) const
{
	return UNinjaCombatFunctionLibrary::ShouldCancelDamageFromParrying(InstigatorASC, TargetASC);
}
