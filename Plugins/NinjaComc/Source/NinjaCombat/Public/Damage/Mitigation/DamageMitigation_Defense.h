// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageMitigation.h"
#include "DamageMitigation_Defense.generated.h"

/**
 * Evaluates defense chance and applies mitigation and resource cost.
 */
UCLASS()
class NINJACOMBAT_API UDamageMitigation_Defense : public UNinjaCombatDamageMitigation
{
	
	GENERATED_BODY()
	
public:

	UDamageMitigation_Defense();

protected:
	
	virtual bool ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
		const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const override;
	
};
