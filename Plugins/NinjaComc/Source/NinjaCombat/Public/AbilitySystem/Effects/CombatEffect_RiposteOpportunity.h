// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_RiposteOpportunity.generated.h"

/**
 * Applies a riposte opportunity from a viable target to the attacker.
 */
UCLASS()
class NINJACOMBAT_API UCombatEffect_RiposteOpportunity : public UGameplayEffect
{
	
	GENERATED_BODY()

public:

	UCombatEffect_RiposteOpportunity();
	
};
