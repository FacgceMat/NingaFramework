// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Effects/CombatEffect_Damage.h"
#include "CombatEffect_ParryHit.generated.h"

/**
 * Base Gameplay Effect that can be used for Parry Damage.
 * 
 * Parry usually does not apply damage, but we still need to apply "zero" damage
 * to trigger the reaction flow for the parry attack.
 *
 * For that purpose, we need the damage calculation and also the correct damage
 * requirement for the parry attack.
 */
UCLASS()
class NINJACOMBAT_API UCombatEffect_ParryHit : public UCombatEffect_Damage
{
	
	GENERATED_BODY()

public:

	UCombatEffect_ParryHit(const FObjectInitializer& ObjectInitializer);

protected:

	/** Base damage modifier to reduce/zero the damage. */
	float BaseDamageModifier;	
	
};
