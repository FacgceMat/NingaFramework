// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "GameplayEffectCustomApplicationRequirement.h"
#include "CombatRequirement_Alive.generated.h"

/**
 * Checks if a character is alive.
 */
UCLASS()
class NINJACOMBAT_API UCombatRequirement_Alive : public UGameplayEffectCustomApplicationRequirement
{
	
	GENERATED_BODY()
	
public:

	UCombatRequirement_Alive(const FObjectInitializer& ObjectInitializer);
	
	// -- Begin Custom Application Requirement implementation
	virtual bool CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect, const FGameplayEffectSpec& Spec, UAbilitySystemComponent* ASC) const override;
	// -- End Custom Application Requirement implementation

protected:

	FGameplayAttribute HealthAttribute;
	
};
