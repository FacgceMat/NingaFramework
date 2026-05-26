// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Requirements/CombatRequirement_Combatant.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "Components/NinjaCombatManagerComponent.h"

UCombatRequirement_Combatant::UCombatRequirement_Combatant(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
}

bool UCombatRequirement_Combatant::CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect, const FGameplayEffectSpec& Spec, UAbilitySystemComponent* ASC) const
{
	const AActor* Combatant = ASC->GetAvatarActor();
	if (!IsValid(Combatant))
	{
		// Should never happen, but let's play safe.
		return false;
	}

	static constexpr bool bEnforceInterface = true;
	const UNinjaCombatManagerComponent* CombatManager = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(Combatant, bEnforceInterface);
	return IsValid(CombatManager);
}
