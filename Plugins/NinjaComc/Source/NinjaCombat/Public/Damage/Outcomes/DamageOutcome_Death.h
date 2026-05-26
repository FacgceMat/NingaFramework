// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageOutcome.h"
#include "DamageOutcome_Death.generated.h"

/**
 * Final fallback for fatal damage.
 *
 * If no previous outcome resolved the fatal hit (e.g. Knockdowns or Last Stands), this outcome 
 * transitions the owner into the death state, and selects the death gameplay event.
 */
UCLASS(DisplayName = "Death")
class NINJACOMBAT_API UDamageOutcome_Death : public UNinjaCombatDamageOutcome
{
	
	GENERATED_BODY()
	
public:

	UDamageOutcome_Death();

protected:

	virtual bool HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
		FDamageOutcomeContext& OutcomeContext) const override;
	
};
