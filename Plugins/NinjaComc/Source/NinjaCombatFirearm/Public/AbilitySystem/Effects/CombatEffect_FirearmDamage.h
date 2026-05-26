// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_FirearmDamage.generated.h"

/**
 * Gameplay Effect configured to apply firearm damage using the provided firearm data.
 * It also integrates correctly with the "death" effect application on demand. 
 */
UCLASS()
class NINJACOMBATFIREARM_API UCombatEffect_FirearmDamage : public UGameplayEffect
{
	
	GENERATED_BODY()
	
public:
	
	UCombatEffect_FirearmDamage(const FObjectInitializer& ObjectInitializer);
	
};
