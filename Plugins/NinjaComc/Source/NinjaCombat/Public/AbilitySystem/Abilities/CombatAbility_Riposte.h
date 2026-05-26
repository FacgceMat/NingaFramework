// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "CombatAbility_Attack.h"
#include "CombatAbility_Riposte.generated.h"

/**
 * A specialized attack that requires a riposte opportunity window.
 *
 * This ability may also apply a riposte effect to the owner. These can represent
 * many things, such as temporary benefits, special resources gained, and so on. 
 */
UCLASS()
class NINJACOMBAT_API UCombatAbility_Riposte : public UCombatAbility_Attack
{
	
	GENERATED_BODY()

public:

	UCombatAbility_Riposte(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

protected:

	/** Gameplay effect whenever a successful riposte happens. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Parry and Riposte")
	TSubclassOf<UGameplayEffect> SuccessfulRiposteEffectClass;

	/** Level of the Riposte Gameplay Effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Parry and Riposte")
	float SuccessfulRiposteEffectLevel;

	/**
	 * On top of the base functionality, we need to check the handles to determine if the
	 * "Successful Riposte Effect Class" must be applied to the owner as well.
	 */
	virtual void HandleMeleeGameplayEffectApplied_Implementation(const UNinjaCombatMeleeScan* MeleeScan,
		const FHitResult& HitResult, const TArray<FActiveGameplayEffectHandle>& Handles) override;
	
};
