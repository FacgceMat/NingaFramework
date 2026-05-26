// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageMitigation.h"
#include "DamageMitigation_Armor.generated.h"

/**
 * Applies flat armor reduction to incoming damage.
 */
UCLASS()
class NINJACOMBAT_API UDamageMitigation_Armor : public UNinjaCombatDamageMitigation
{
	
	GENERATED_BODY()

public:

	UDamageMitigation_Armor();

protected:
	
	virtual bool ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
		const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const override;	
	
};
