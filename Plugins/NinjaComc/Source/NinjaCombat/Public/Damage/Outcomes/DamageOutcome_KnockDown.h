// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageOutcome.h"
#include "DamageOutcome_KnockDown.generated.h"

class UNinjaCombatManagerComponent;

/**
 * Resolves fatal damage by entering the knocked down state.
 *
 * This outcome is optional. If present in the Damage Outcome pipeline, it becomes responsible 
 * for validating whether the owner can enter the knocked down state using the current gameplay 
 * configuration and attributes.
 */
UCLASS()
class NINJACOMBAT_API UDamageOutcome_KnockDown : public UNinjaCombatDamageOutcome
{
	
	GENERATED_BODY()

public:

	UDamageOutcome_KnockDown();

protected:

	virtual bool HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
		FDamageOutcomeContext& OutcomeContext) const override;

	/** Checks whether the owner is currently configured to enter the knocked down state. */
	static bool CanResolveKnockDown(const UNinjaCombatManagerComponent* CombatManager);
	
};