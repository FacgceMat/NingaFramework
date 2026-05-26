// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectCustomApplicationRequirement.h"
#include "CombatRequirement_MeleeDamage.generated.h"

/**
 * Checks if melee damage can be applied to a target.
 *
 * It will avoid damage if there are any invincibility tags present or a matched parry.
 * 
 * Please keep in mind that by cancelling the damage here will abort the entire damage flow,
 * which leads to no hit animations, sounds and other feedback being triggered.
 *
 * If you want to cancel damage, but need those feedbacks or any other element, then cancel
 * the incoming damage in the Damage Manager instead (including invulnerability).
 */
UCLASS()
class NINJACOMBAT_API UCombatRequirement_MeleeDamage : public UGameplayEffectCustomApplicationRequirement
{
	
	GENERATED_BODY()

public:

	UCombatRequirement_MeleeDamage(const FObjectInitializer& ObjectInitializer);

	// -- Begin Custom Application Requirement implementation
	virtual bool CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect, const FGameplayEffectSpec& Spec, UAbilitySystemComponent* TargetASC) const override;
	// -- End Custom Application Requirement implementation

protected:

	/**
	 * Checks if the owner is invulnerable.
	 */
	virtual bool IsInvulnerable(const UAbilitySystemComponent* InstigatorASC, const UAbilitySystemComponent* TargetASC) const;

	/**
	 * Checks if the target is parrying our current attack.
	 */
	virtual bool IsParrying(const UAbilitySystemComponent* InstigatorASC, const UAbilitySystemComponent* TargetASC) const;
	
};
