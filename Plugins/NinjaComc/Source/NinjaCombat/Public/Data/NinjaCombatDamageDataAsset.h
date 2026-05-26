// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "NinjaCombatDamageDataAsset.generated.h"

class UGameplayEffect;
class UNinjaCombatDamageCosmetics;
class UNinjaCombatDamageOutcome;

/**
 * Configures the damage management pipeline.
 * 
 * These assets can be created for groups of characters or individual characters,
 * with specific requirements. Once configured, they are added to the Combat Manager.
 */
UCLASS()
class NINJACOMBAT_API UNinjaCombatDamageDataAsset : public UDataAsset
{
	
	GENERATED_BODY()

public:

	/** Determines if the character will go into ragdoll during the death flow. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Setup")
	bool bEnableRagdollOnDeath;	
	
	/**
	 * Lifespan applied when destroying the owner.
	 *
	 * A value of zero will destroy the actor immediately, once fatal damage has been applied
	 * and the death flow ha reached the final state, where the actor can be removed.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Setup")
	float LifespanOnDeath;

	/**
	 * A maximum amount of time to wait for a Death Ability (or similar) to kill the character.
	 *
	 * Fallback mechanism that always ensures that the character will be destroyed, regardless
	 * of the Abilities or other systems properly calling the Death Workflow.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Setup")
	float DeathTimeLimit;
	
	/**
	 * Authoritative damage outcomes executed after damage is resolved.
	 *
	 * Outcomes represent gameplay consequences such as death state transitions,
	 * corpse spawning, knockdowns, loot creation, or other state changes.
	 *
	 * These execute on the server when damage is applied, and may optionally
	 * execute on clients when damage entries replicate.
	 *
	 * They must not contain cosmetic-only logic. For visuals, use Damage Cosmetics.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, Category = "Damage Setup")
	TArray<TObjectPtr<UNinjaCombatDamageOutcome>> DamageOutcomes;
	
	/**
	 * Cosmetic damage handlers executed for every applied damage.
	 *
	 * These are triggered through Gameplay Cues and are guaranteed to run on clients.
	 * They are cosmetic-only and must not contain authoritative gameplay logic, as 
	 * they do not execute on dedicated servers.
	 * 
	 * For gameplay logic, use the Damage Outcome type.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Instanced, Category = "Damage Setup")
	TArray<TObjectPtr<UNinjaCombatDamageCosmetics>> DamageCosmetics;

	UNinjaCombatDamageDataAsset();

private:
	
	template<typename T>
	T* AddDefaultOutcome()
	{
		static_assert(TIsDerivedFrom<T, UNinjaCombatDamageOutcome>::IsDerived, "T must derive from UNinjaCombatDamageOutcome");

		const FName InstanceName = MakeUniqueObjectName(this, T::StaticClass());
		T* Instance = NewObject<T>(this, T::StaticClass(), InstanceName);
		DamageOutcomes.Add(Instance);
		return Instance;
	}

	template<typename T>
	T* AddDefaultCosmetic()
	{
		static_assert(TIsDerivedFrom<T, UNinjaCombatDamageCosmetics>::IsDerived, "T must derive from UNinjaCombatDamageCosmetics");

		const FName InstanceName = MakeUniqueObjectName(this, T::StaticClass());
		T* Instance = NewObject<T>(this, T::StaticClass(), InstanceName);
		DamageCosmetics.Add(Instance);
		return Instance;
	}
	
#if WITH_EDITOR
public:
	
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
	
#endif		
};
