// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageCosmetics.h"
#include "DamageCosmetics_DamageSense.generated.h"

/**
 * Sends a Damage Event to the AI Perception System.
 */
UCLASS(DisplayName = "Damage AI Sense")
class NINJACOMBAT_API UDamageCosmetics_DamageSense : public UNinjaCombatDamageCosmetics
{
	
	GENERATED_BODY()

public:

	UDamageCosmetics_DamageSense();
	
	virtual void HandleDamage_Implementation(UActorComponent* DamageManager, 
		const FGameplayCueParameters& Parameters) const override;
	
};
