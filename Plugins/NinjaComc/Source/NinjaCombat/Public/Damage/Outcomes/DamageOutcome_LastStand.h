// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageOutcome.h"
#include "DamageOutcome_LastStand.generated.h"

class UNinjaCombatManagerComponent;

/**
 * Resolves fatal damage by triggering Last Stand.
 *
 * This outcome is opt-in. If present in the Damage Outcome pipeline, it becomes responsible for 
 * checking whether the owner can consume a Last Stand and, if so, resolving the fatal hit before 
 * the Death can run event can run.
 */
UCLASS()
class NINJACOMBAT_API UDamageOutcome_LastStand : public UNinjaCombatDamageOutcome
{
	
	GENERATED_BODY()

public:

	UDamageOutcome_LastStand();

protected:

	/** Applies the effects of a Last Stand. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Outcome", NoClear)
	TSubclassOf<UGameplayEffect> LastStandEffectClass;	
	
	virtual bool HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
		FDamageOutcomeContext& OutcomeContext) const override;

	/** Checks whether the owner currently has a valid Last Stand available. */
	static bool CanResolveLastStand(const UNinjaCombatManagerComponent* CombatManager);
	
	/** Applies the effects from the last stand. */
	void CommitLastStand(const UNinjaCombatManagerComponent* CombatManager) const;
	
};