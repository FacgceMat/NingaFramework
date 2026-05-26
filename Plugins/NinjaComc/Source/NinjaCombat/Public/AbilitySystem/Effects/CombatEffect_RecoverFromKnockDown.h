// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_RecoverFromKnockDown.generated.h"

/**
 * An effect that can be used for the base recovery from a knockout.
 */
UCLASS()
class NINJACOMBAT_API UCombatEffect_RecoverFromKnockDown : public UGameplayEffect
{
	
	GENERATED_BODY()
	
public:
	
	UCombatEffect_RecoverFromKnockDown();
	
};

