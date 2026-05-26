// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Requirements/CombatRequirement_Stagger.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"

UCombatRequirement_Stagger::UCombatRequirement_Stagger(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bAutomaticallyStaggerFromParry = true;
	PoiseAttribute = UNinjaCombatAttributeSet::GetPoiseAttribute();
	PoiseDamageAttribute = UNinjaCombatAttributeSet::GetPoiseDamageAttribute();
}

bool UCombatRequirement_Stagger::CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect,
	const FGameplayEffectSpec& Spec, UAbilitySystemComponent* ASC) const
{
	// The character is dead and cannot be staggered.
	if (IsDead(ASC))
	{
		return false;
	}

	// If parry is set to automatically stagger, this is enough.
	const UAbilitySystemComponent* InstigatorASC = Spec.GetEffectContext().GetInstigatorAbilitySystemComponent();
	if (bAutomaticallyStaggerFromParry && IsParrying(InstigatorASC, ASC))
	{
		return true;
	}
	
	// Evaluate Poise and Poise Damage attributes to check the stagger.
	return HasDepletedPoise(ASC);
}

bool UCombatRequirement_Stagger::HasDepletedPoise(const UAbilitySystemComponent* AbilityComponent) const
{
	checkf(AbilityComponent, TEXT("Sanity Check: Unexpectedly encountered a null ASC"));

	if (!AbilityComponent->HasAttributeSetForAttribute(PoiseAttribute) || !AbilityComponent->HasAttributeSetForAttribute(PoiseDamageAttribute))
	{
		// No poise attributes, not possible to track poise/stagger.
		return false;
	}

	const float Poise = AbilityComponent->GetNumericAttribute(PoiseAttribute);
	const float PoiseDamage = AbilityComponent->GetNumericAttribute(PoiseDamageAttribute);
	return PoiseDamage >= Poise;	
}