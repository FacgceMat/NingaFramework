// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "CombatRequirement_Parry.h"
#include "GameplayEffectCustomApplicationRequirement.h"
#include "CombatRequirement_Stagger.generated.h"

/**
 * Checks the conditions necessary to apply the Stagger effect.
 *
 * By default, this check covers the following relevant scenarios:
 * 
 * - The effect is being applied by a Parry ability and the owner is in a Parry Window.
 * - The effect is applying poise damage that depletes the current poise, leading to a stagger.
 * - If the character is dead, this effect will never be applied.
 */
UCLASS()
class NINJACOMBAT_API UCombatRequirement_Stagger : public UCombatRequirement_Parry
{
	
	GENERATED_BODY()
	
public:

	UCombatRequirement_Stagger(const FObjectInitializer& ObjectInitializer);
	
	// -- Begin Custom Application Requirement implementation
	virtual bool CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect, const FGameplayEffectSpec& Spec, UAbilitySystemComponent* ASC) const override;
	// -- End Custom Application Requirement implementation

protected:

	/** If set to true, staggers automatically. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stagger Requirement")
	bool bAutomaticallyStaggerFromParry = true;
	
	/** Poise Attribute used for the check. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stagger Requirement")
	FGameplayAttribute PoiseAttribute;

	/** Poise Damage Attribute used for the check. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Stagger Requirement")
	FGameplayAttribute PoiseDamageAttribute;

	/**
	 * Checks if poise has been depleted.
	 */
	virtual bool HasDepletedPoise(const UAbilitySystemComponent* AbilityComponent) const;
	
};
