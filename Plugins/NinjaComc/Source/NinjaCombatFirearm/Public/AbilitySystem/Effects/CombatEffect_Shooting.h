// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_Shooting.generated.h"

/**
 * Applies the shooting state and applies the muzzle gameplay cue.
 */
UCLASS()
class NINJACOMBATFIREARM_API UCombatEffect_Shooting : public UGameplayEffect
{
	
	GENERATED_BODY()
	
public:
	
	UCombatEffect_Shooting();
	
};
