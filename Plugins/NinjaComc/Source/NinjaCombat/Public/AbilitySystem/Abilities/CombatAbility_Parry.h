// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "CombatAbility_Attack.h"
#include "CombatAbility_Parry.generated.h"

/**
 * A specialized attack that applies the parry damage type.
 *
 * This ability may also apply a parry effect to the owner, potentially representing a
 * follow-up window, such as a "riposte opportunity", that can be used as a prerequisite
 * from another ability, for that type of attack.
 */
UCLASS()
class NINJACOMBAT_API UCombatAbility_Parry : public UCombatAbility_Attack
{
	
	GENERATED_BODY()
	
public:

	UCombatAbility_Parry(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:

	/** Gameplay effect whenever a successful parry happens. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Parry and Riposte")
	TSubclassOf<UGameplayEffect> SuccessfulParryEffectClass;

	/** Level of the Parry Gameplay Effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Parry and Riposte")
	float SuccessfulParryEffectLevel;
	
	/**
	 * On top of the base functionality, we need to check the handles to determine if the
	 * "Successful Parry Effect Class" must be applied to the owner as well.
	 */
	virtual void HandleMeleeGameplayEffectApplied_Implementation(const UNinjaCombatMeleeScan* MeleeScan,
		const FHitResult& HitResult, const TArray<FActiveGameplayEffectHandle>& Handles) override;
	
};
