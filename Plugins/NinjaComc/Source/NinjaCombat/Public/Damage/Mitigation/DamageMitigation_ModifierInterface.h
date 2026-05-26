// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageMitigation.h"
#include "DamageMitigation_ModifierInterface.generated.h"

/**
 * Allows gameplay to modify the damage through the Damage Modifier interface.
 */
UCLASS()
class NINJACOMBAT_API UDamageMitigation_ModifierInterface : public UNinjaCombatDamageMitigation
{
	
	GENERATED_BODY()
	
public:

	UDamageMitigation_ModifierInterface();

protected:
	
	virtual bool ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
		const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const override;
	
	/** 
	 * Gathers all candidate objects that might implement the modifier interface.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Mitigation")
	TArray<UObject*> GatherModifierCandidates(const UNinjaCombatManagerComponent* CombatManager) const;
	
};
