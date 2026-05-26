// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayModMagnitudeCalculation.h"
#include "CombatCalculation_ComboCount.generated.h"

/**
 * Exposes the current combo count, so it can be used in the gameplay effect calculation.
 * 
 * Usually, this would be used as a Custom Calculation Class for a magnitude for the main
 * Damage Execution from Ninja Combat (or similar).
 *
 * Also, the value itself is not meant to be used directly but instead, it should be used
 * as the index in Curve/Lookup table that provides the actual modifier.
 */
UCLASS()
class NINJACOMBAT_API UCombatCalculation_ComboCount : public UGameplayModMagnitudeCalculation
{
	
	GENERATED_BODY()

public:

	UCombatCalculation_ComboCount();
	
	// -- Begin Magnitude Calculation implementation
	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;
	// -- End Magnitude Calculation implementation
};
