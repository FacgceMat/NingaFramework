// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectExecutionCalculation.h"
#include "CombatExecution_FirearmDamage.generated.h"

/**
 * Calculates the damage to apply considering the following info from the context:
 * 
 * 1. The firearm provided and its base damage, which could come from many different sources.
 * 2. If the damage is applied by a near blast, in which case we need to multiply by pellets.
 * 3. The amount of pellets provided by the firearm data.
 */
UCLASS()
class NINJACOMBATFIREARM_API UCombatExecution_FirearmDamage : public UGameplayEffectExecutionCalculation
{
	
	GENERATED_BODY()
	
public:
	
	UCombatExecution_FirearmDamage();
	
	virtual void Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, 
		FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const override;
	
protected:
	
	/** 
	 * Tries to check if the execution parameters has a context that indicates a near blast hit.
	 * It requires the appropriate combat effect context to determine that. Otherwise, returns false.
	 */
	static bool IsFromNearBlast(const FGameplayEffectSpec& Spec);
	
};
