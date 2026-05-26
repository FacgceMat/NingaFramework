// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageMitigation.h"
#include "DamageMitigation_Block.generated.h"

class AActor;
class UNinjaCombatManagerComponent;
struct FDamageCalculationInput;
struct FDamageCalculationOutput;

/**
 * Attempts to resolve this hit as a block.
 *
 * This mitigation checks whether the owner is currently blocking, validates the incoming angle 
 * when directional blocking is enabled, rolls block chance, and, on success, mitigates damage 
 * while consuming stamina based on the configured block cost rate.
 */
UCLASS()
class NINJACOMBAT_API UDamageMitigation_Block : public UNinjaCombatDamageMitigation
{
	
	GENERATED_BODY()
	
public:

	UDamageMitigation_Block();

protected:
	
	virtual bool ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
		const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const override;

	/** Checks if the owner is currently in a valid state to block this hit. */
	static bool CanBlockHit(const UNinjaCombatManagerComponent* CombatManager, const FDamageCalculationInput& Input);

	/** Checks whether the instigator is inside the valid block angle. */
	static bool IsWithinBlockAngle(const UNinjaCombatManagerComponent* CombatManager, const AActor* DamageInstigator, float BlockAngle);
	
};