// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectCustomApplicationRequirement.h"
#include "CombatRequirement_Combatant.generated.h"

/**
 * Checks that the target is a combatant (implements the Combat System Interface and has a Combat Manager).
 */
UCLASS()
class NINJACOMBAT_API UCombatRequirement_Combatant : public UGameplayEffectCustomApplicationRequirement
{
	
	GENERATED_BODY()

public:

	UCombatRequirement_Combatant(const FObjectInitializer& ObjectInitializer);
	
	// -- Begin Custom Application Requirement implementation
	virtual bool CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect, const FGameplayEffectSpec& Spec, UAbilitySystemComponent* ASC) const override;
	// -- End Custom Application Requirement implementation
	
};
