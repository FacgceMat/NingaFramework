// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_LockedBySource.generated.h"

/**
 * Adds the target lock effect to indicate that the avatar is locked on a target.
 */
UCLASS()
class NINJACOMBAT_API UCombatEffect_LockedBySource : public UGameplayEffect
{
	
	GENERATED_BODY()

public:

	UCombatEffect_LockedBySource();
	
};
