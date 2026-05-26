// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Types/FDamageEntry.h"
#include "Types/FDamageResolution.h"
#include "UObject/Object.h"
#include "NinjaCombatDamageOutcome.generated.h"

class UNinjaCombatManagerComponent;

/**
 * Base implementation for a Damage Outcome
 *
 * These will always play on both server and clients and should focus on gameplay 
 * logic, such as integration with the perception system, spawning loot/pickups, etc.
 * 
 * To avoid unnecessary client calls for authority-only outcomes, you can also mark
 * instances as "authority only" to completely disable them on clients. 
 */
UCLASS(Abstract, Const, Blueprintable, BlueprintType, DefaultToInstanced, EditInlineNew)
class NINJACOMBAT_API UNinjaCombatDamageOutcome : public UObject
{
	
	GENERATED_BODY()
	
public:

	/** 
	 * Entry point for the execution. 
	 * 
	 * Mostly meant to be used internally by the Combat Manager. It's responsible for data
	 * validation and most importantly, ensuring that the authority policy is respected.
	 */
	void Execute(UNinjaCombatManagerComponent* CombatManager, FDamageOutcomeContext& OutcomeContext) const;	

protected:

	/** Gameplay tag that identifies this outcome. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Outcome", meta = (Categories = "Combat.Damage.Outcome"))
	FGameplayTag OutcomeTag;
	
	/** 
	 * Whether this outcome should execute on clients when damage replicates.
	 * If false, execution only happens in the server/network authority.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Outcome")
	bool bExecuteOnClients = true;

	/** Blueprint extension point. Safe to implement. */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Damage|Outcome")
	bool HandleDamage(UNinjaCombatManagerComponent* CombatManager, FDamageOutcomeContext& OutcomeContext) const;

	/** Utility: Returns true if the damage was fatal. */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Outcome")
	static bool IsFatalHit(const FDamageEntry& DamageEntry);

	/** Utility: Returns true if the damage was blocked. */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Outcome")
	static bool IsBlockedHit(const FDamageEntry& DamageEntry);

	/** Utility: Returns true if the hit was critical. */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Outcome")
	static bool IsCriticalHit(const FDamageEntry& DamageEntry);	
	
};
