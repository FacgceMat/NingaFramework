// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Requirements/CombatRequirement_Alive.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"

UCombatRequirement_Alive::UCombatRequirement_Alive(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	HealthAttribute = UNinjaCombatAttributeSet::GetHealthAttribute();
}

bool UCombatRequirement_Alive::CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect,
	const FGameplayEffectSpec& Spec, UAbilitySystemComponent* ASC) const
{
	if (!ASC->HasAttributeSetForAttribute(HealthAttribute))
	{
		return false;
	}

	const float Health = ASC->GetNumericAttribute(HealthAttribute);
	return Health > 0.f && !ASC->HasMatchingGameplayTag(Tag_Combat_State_Dead);
}
