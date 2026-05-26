// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayModMagnitudeCalculation.h"
#include "CombatCalculation_KnockDownRecoveryHealth.generated.h"

/**
 * Calculates how much health should be granted when the combatant recovers from a knockdown.
 */
UCLASS()
class NINJACOMBAT_API UCombatCalculation_KnockDownRecoveryHealth : public UGameplayModMagnitudeCalculation
{
	
	GENERATED_BODY()

public:

	UCombatCalculation_KnockDownRecoveryHealth();
	
	// -- Begin Magnitude Calculation implementation
	virtual float CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const override;
	// -- End Magnitude Calculation implementation
	
};
