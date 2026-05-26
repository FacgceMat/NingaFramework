// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageOutcome.h"
#include "DamageOutcome_DamageSense.generated.h"

UENUM(BlueprintType)
enum class EDamageSenseValueMode : uint8
{
	/** Provides the raw damage value, as provided by the damage entry. */
	RawValue,
	
	/** Normalizes the value using a "max health" attribute as a reference. Allows values larger than 1.0. */ 
	Normalized,
	
	/** Normalizes the value using a "max health" attribute as a reference and clamps it to [0, 1] range. */
	NormalizedAndClamped
};

/**
 * Sends a Damage Event to the AI Perception System.
 */
UCLASS(DisplayName = "Damage AI Sense")
class NINJACOMBAT_API UDamageOutcome_DamageSense : public UNinjaCombatDamageOutcome
{
	
	GENERATED_BODY()
	
public:
	
	UDamageOutcome_DamageSense();

protected:
	
	/** If true, damage is normalized against the selected attribute. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Outcome")
	EDamageSenseValueMode DamageValueMode;

	/** Attribute used as normalization base (e.g. MaxHealthTotal). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage Outcome", meta = (EditCondition = "DamageValueMode != EDamageSenseValueMode::RawValue"))
	FGameplayAttribute NormalizationAttribute;

	virtual bool HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager, 
		FDamageOutcomeContext& OutcomeContext) const override;
	
	/** 
	 * Checks if the Combat Manager is owned by a Bot Pawn.
	 * The Damage Sense is only relevant if that's the case.
	 */
	static bool IsPlayerControlledPawn(const UNinjaCombatManagerComponent* CombatManager);
	
};
