// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/NinjaCombatGameplayCueManager.h"
#include "UObject/Object.h"
#include "NinjaCombatDamageCosmetics.generated.h"

class UActorComponent;

/**
 * Base implementation for Damage Cosmetics.
 * 
 * These will play through the Gameplay Cue system and should never carry and meaningful
 * gameplay functionality, since they won't run on server and may not be guaranteed.
 */
UCLASS(Abstract, Const, Blueprintable, BlueprintType, DefaultToInstanced, EditInlineNew)
class NINJACOMBAT_API UNinjaCombatDamageCosmetics : public UObject
{
	
	GENERATED_BODY()

public:
	
	/**
	 * Handles a cosmetic aspect of incoming damage.
	 *
	 * @param DamageManager		Damage Manager that received the damage.
	 * @param Parameters		Gameplay Cue Parameters containing the damage information.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Damage|Cosmetics")
	void HandleDamage(UActorComponent* DamageManager, const FGameplayCueParameters& Parameters) const;
	
protected:

	/**
	 * Evaluates if the Cue Parameters Struct contains a melee damage.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsMeleeDamage(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates if the Cue Parameters Struct contains a ranged damage.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsRangedDamage(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates if the Cue Parameters Struct represents recurring damage.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsRecurringDamage(const FGameplayCueParameters& Parameters);
	
	/**
	 * Evaluates if the incoming damage was blocked.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsBlockedHit(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates if the incoming damage was a guard breaker.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsBreakerHit(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates if the incoming damage was staggering.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsStaggerHit(const FGameplayCueParameters& Parameters);
	
	/**
	 * Evaluates if the incoming damage was a critical hit.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsCriticalHit(const FGameplayCueParameters& Parameters);
	
	/**
	 * Evaluates if the incoming damage was fatal.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsFatalHit(const FGameplayCueParameters& Parameters);
	
	/**
	 * Evaluates if the Cue Parameters Struct informs the owner is dead.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsDead(const FGameplayCueParameters& Parameters);
	
	/**
	 * Evaluates of the damage source is authoritative.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsSourceAuthoritative(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates of the damage source is locally Controlled.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsSourceLocallyController(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates of the damage target is authoritative.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsTargetAuthoritative(const FGameplayCueParameters& Parameters);

	/**
	 * Evaluates of the damage target is locally Controlled.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Damage|Cosmetics")
	static bool IsTargetLocallyController(const FGameplayCueParameters& Parameters);
	
};
