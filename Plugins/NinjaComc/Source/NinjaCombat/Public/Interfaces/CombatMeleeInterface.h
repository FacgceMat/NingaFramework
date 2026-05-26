// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "UObject/Interface.h"
#include "CombatMeleeInterface.generated.h"

class UMeshComponent;
class UNiagaraComponent;
class UShapeComponent;

UINTERFACE(MinimalAPI)
class UCombatMeleeInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines basic methods for a source of melee damage.
 */
class NINJACOMBAT_API ICombatMeleeInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Provides the main mesh component that represents the melee attacker.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	UMeshComponent* GetMeleeMesh() const;
	virtual UMeshComponent* GetMeleeMesh_Implementation() const;

	/**
	 * Provides the main mesh component that represents the melee attacker, filtered by a gameplay tag.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	UMeshComponent* GetMeleeMeshByTag(FGameplayTag ComponentTag) const;
	virtual UMeshComponent* GetMeleeMeshByTag_Implementation(FGameplayTag ComponentTag) const;
	
	/**
	 * Provides the shape component used for collision overlaps.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	UShapeComponent* GetMeleeOverlap() const;
	virtual UShapeComponent* GetMeleeOverlap_Implementation() const;

	/**
	 * Provides the shape component used for collision overlaps, filtered by a gameplay tag.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	UShapeComponent* GetMeleeOverlapByTag(FGameplayTag ComponentTag) const;
	virtual UShapeComponent* GetMeleeOverlapByTag_Implementation(FGameplayTag ComponentTag) const;	
	
	/**
	 * Provides the Gameplay Effect applied when the source hits a target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	TSubclassOf<UGameplayEffect> GetHitEffectClass() const;
	virtual TSubclassOf<UGameplayEffect> GetHitEffectClass_Implementation() const;

	/**
	 * Provides the Gameplay Effect level used when applying this interface's Effect Class.
	 * Returning zero or lower will nullify the outcome of this method.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	float GetHitEffectLevel() const;
	virtual float GetHitEffectLevel_Implementation() const;

	/**
	 * Allows a damage value to be optionally provided by a Weapon Implementation.
	 * If no damage value is to be provided, then this function will return false.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	bool GetDamage(float& OutDamage) const;
	virtual bool GetDamage_Implementation(float& OutDamage) const;

	/**
	 * Allows a poise consumption value to be optionally provided by a Weapon Implementation.
	 * If no poise consumption value is to be provided, then this function will return false.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	bool GetPoiseConsumption(float& OutPoiseConsumption) const;
	virtual bool GetPoiseConsumption_Implementation(float& OutPoiseConsumption) const;
	
	/**
	 * Provides a Niagara System used as the Attack Trail.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	TArray<UNiagaraComponent*> GetAttackTrails() const;
	virtual TArray<UNiagaraComponent*> GetAttackTrails_Implementation() const;

	/**
	 * Provides the strength of the melee hit, for physical animations. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	float GetMeleeHitPhysicalStrength() const;
	virtual float GetMeleeHitPhysicalStrength_Implementation() const;
	
	/**
	 * Provides a Niagara System used as the Impact Trail.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Melee Combat")
	TArray<UNiagaraComponent*> GetImpactTrails() const;
	virtual TArray<UNiagaraComponent*> GetImpactTrails_Implementation() const;

	/**
	 * Starts rendering melee trails, considering the current tags.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Interfaces|Melee Combat")
	void StartMeleeTrailsCosmetics(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags);
	virtual void StartMeleeTrailsCosmetics_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) { }

	/**
	 * Stops rendering melee trails, considering the current tags.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Interfaces|Melee Combat")
	void StopMeleeTrailsCosmetics(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags);
	virtual void StopMeleeTrailsCosmetics_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) { }
	
	/**
	 * Allows the weapon to react to melee damage that has been applied to a target.
	 *
	 * @param HitResult		Information about the Hit that generated this damage.
	 * @param SourceTags	Aggregated tags from the source that applied the damage.
	 * @param TargetTags	Aggregated tags from the target that received the damage.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Interfaces|Melee Combat")
	void HandleMeleeDamageCosmetics(const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const;
	virtual void HandleMeleeDamageCosmetics_Implementation(const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const { }	
	
};
