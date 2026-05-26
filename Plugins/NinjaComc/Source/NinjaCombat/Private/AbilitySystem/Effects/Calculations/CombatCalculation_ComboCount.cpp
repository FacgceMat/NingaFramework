// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Calculations/CombatCalculation_ComboCount.h"

#include "NinjaCombatTags.h"

UCombatCalculation_ComboCount::UCombatCalculation_ComboCount()
{
}

float UCombatCalculation_ComboCount::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
	static constexpr bool bWarn = false;
	static constexpr float Default = 0.f;

	const float ComboCount = Spec.GetSetByCallerMagnitude(Tag_Combat_Data_ComboCount, bWarn, Default); 
	return ComboCount;
}
