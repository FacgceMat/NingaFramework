// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Providers/Animation/AnimationProvider_Weapon.h"
#include "AnimationProvider_EquipmentWeapon.generated.h"

/**
 * Tries to obtain data from a weapon actor that granted the ability, or an effect causer actor.
 * The effect causer actor is obtained from the Equipment Instance via reflection.
 */
UCLASS(meta = (DisplayName = "Weapon (Equipment)"))
class NINJACOMBATINVENTORY_API UAnimationProvider_EquipmentWeapon : public UAnimationProvider_Weapon
{
	
	GENERATED_BODY()
	
protected:
	
	virtual UObject* GetSourceObject(const UGameplayAbility* Ability) const override; 
	
};
