// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageMitigation.h"
#include "DamageMitigation_Absorption.generated.h"

/**
 * Applies absorption (e.g., shields) to incoming damage.
 */
UCLASS()
class NINJACOMBAT_API UDamageMitigation_Absorption : public UNinjaCombatDamageMitigation
{
	
	GENERATED_BODY()
	

public:

	UDamageMitigation_Absorption();

protected:
	
	virtual bool ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
		const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const override;	
	
};
