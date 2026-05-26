// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "NinjaCombatDamageMitigation.generated.h"

class UNinjaCombatManagerComponent;

struct FDamageCalculationInput;
struct FDamageCalculationOutput;

/**
 * Represents a Damage Mitigation Stage.
 *
 * These are designed to be a flexible way to modify the mitigation pipeline without drastic changes
 * to the Combat Manager or even a customized Defense Manager component.
 * 
 * Mitigation objects are meant to be used as CDO and as such, they must not carry any state. If any
 * state is required, it should go into a custom Combat Manager or the combatant class.
 */
UCLASS(Abstract, Const, Blueprintable, BlueprintType, DefaultToInstanced, EditInlineNew)
class NINJACOMBAT_API UNinjaCombatDamageMitigation : public UObject
{
	
	GENERATED_BODY()

public:

	/** Gameplay tag that identifies this mitigation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Mitigation", meta = (Categories = "Combat.Damage.Mitigation"))
	FGameplayTag MitigationTag;
	
	/** Gameplay tags indicating damage that cannot be mitigated by this class. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Mitigation")
	FGameplayTagContainer MitigationBlockingTags;

	UNinjaCombatDamageMitigation();
	
	/**
	 * Executes this mitigation stage.
	 *
	 * @param CombatManager		
	 *		The combat manager orchestrating the pipeline. You can retrieve other contextual
	 *		information such as the combatant, actor, or subsystems.
	 * 
	 * @param Input				
	 *		Immutable damage calculation context.
	 * 
	 * @param Output			
	 *		Mutable accumulator. You can also find details on previous executions.
	 *		It can be used to further cancel the execution pipeline too. 
	 * 
	 * @return 
	 *		True if this mitigation modified Output in any meaningful way. When that's the case
	 *		this mitigation's tag will be added to the tag container of executed mitigations.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Mitigation")
	bool MitigateDamage(UNinjaCombatManagerComponent* CombatManager, const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const;

protected:
		
	/** 
	 * Pre-check for the actual mitigation to happen.
	 */
	bool CanApplyMitigation(const FDamageCalculationInput& Input) const;
	
	/** 
	 * Applies this mitigation, once pre-checks have passed.
	 * 
	 * @param CombatManager		Combat manager running the mitigation.
	 * @param Input				Immutable damage calculation context.
	 * @param Output			Mutable accumulator with current outcome and previous executions.
	 * @return					True if this mitigation modified Output in any meaningful way.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Mitigation")
	bool ApplyMitigation(UNinjaCombatManagerComponent* CombatManager, const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const;
	
	/**
	 * Returns the original incoming damage before any mitigation was applied.
	 *
	 * @param Output	The current damage calculation output.
	 * @return			The raw damage value before mitigation stages.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Mitigation")
	static float GetOriginalDamage(const FDamageCalculationOutput& Output);

	/**
	 * Returns the remaining damage after all mitigation entries applied so far.
	 *
	 * @param Output	The current damage calculation output.
	 * @return			The damage that would currently be applied to Health.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Mitigation")
	static float GetRemainingDamage(const FDamageCalculationOutput& Output);

	/**
	 * Returns the snapshot value of an attribute captured at the start of the damage calculation.
	 *
	 * @param Input			The damage calculation input snapshot.
	 * @param Attribute		The attribute to query.
	 * @return				The captured value of the attribute, or 0 if not found.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Mitigation")
	static float GetSnapshotAttribute(const FDamageCalculationInput& Input, const FGameplayAttribute& Attribute);

	/**
	 * Returns the remaining amount of a resource after all mitigation costs applied so far.
	 *
	 * @param Input			The damage calculation input snapshot.
	 * @param Output		The current damage calculation output.
	 * @param Attribute		The resource attribute to evaluate.
	 * @return				The remaining available value of the resource.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Mitigation")
	static float GetRemainingResource(const FDamageCalculationInput& Input, const FDamageCalculationOutput& Output, const FGameplayAttribute& Attribute);

	/**
	 * Adds a mitigation entry that can both reduce damage and consume a resource.
	 * This will register the mitigation under this mitigation's tag.
	 *
	 * @param Output				The damage calculation output to modify.
	 * @param DamageReduced			The amount of damage to reduce.
	 * @param ResourceAttribute		The resource attribute to consume (optional).
	 * @param ResourceCost			The amount of resource to consume.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "NBS|Combat|Mitigation")
	void AddMitigation(FDamageCalculationOutput& Output, float DamageReduced, const FGameplayAttribute& ResourceAttribute, float ResourceCost) const;

	/**
	 * Adds a mitigation entry that only reduces damage.
	 *
	 * @param Output			The damage calculation output to modify.
	 * @param DamageReduced		The amount of damage to reduce.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "NBS|Combat|Mitigation")
	void AddDamageMitigation(FDamageCalculationOutput& Output, float DamageReduced) const;

	/**
	 * Adds a resource cost without reducing damage.
	 *
	 * @param Output		The damage calculation output to modify.
	 * @param Attribute		The resource attribute to consume.
	 * @param Cost			The amount of resource to consume.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "NBS|Combat|Mitigation")
	void AddResourceCost(FDamageCalculationOutput& Output, const FGameplayAttribute& Attribute, float Cost) const;

	/**
	 * Cancels the damage event entirely. This disables consequences such as cues.
	 *
	 * @param Output 
	 *		The damage calculation output to modify.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "NBS|Combat|Mitigation")
	void CancelDamage(FDamageCalculationOutput& Output) const;
	
#if WITH_EDITOR
public:
	
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
	
#endif
};
