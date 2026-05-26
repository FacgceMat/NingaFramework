// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Calculations/CombatCalculation_KnockDownRecoveryHealth.h"

#include "GameplayEffectExecutionCalculation.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"

struct FKnockOutHealthCaptures
{
	DECLARE_ATTRIBUTE_CAPTUREDEF(MaxHealthTotal);
	DECLARE_ATTRIBUTE_CAPTUREDEF(KnockOutHealthPercent);

	/** Provides the proper instance for this struct. */
	static FKnockOutHealthCaptures& Get()
	{
		static FKnockOutHealthCaptures Singleton;
		return Singleton;
	}

private:

	FKnockOutHealthCaptures()
	{
		DEFINE_ATTRIBUTE_CAPTUREDEF(UNinjaCombatAttributeSet, MaxHealthTotal, Source, true);
		DEFINE_ATTRIBUTE_CAPTUREDEF(UNinjaCombatAttributeSet, KnockOutHealthPercent, Source, true);
	}
};

UCombatCalculation_KnockDownRecoveryHealth::UCombatCalculation_KnockDownRecoveryHealth()
{
	RelevantAttributesToCapture.Add(FKnockOutHealthCaptures::Get().MaxHealthTotalDef);
	RelevantAttributesToCapture.Add(FKnockOutHealthCaptures::Get().KnockOutHealthPercentDef);
}

float UCombatCalculation_KnockDownRecoveryHealth::CalculateBaseMagnitude_Implementation(const FGameplayEffectSpec& Spec) const
{
	const FGameplayTagContainer* SourceTags = Spec.CapturedSourceTags.GetAggregatedTags();
	const FGameplayTagContainer* TargetTags = Spec.CapturedTargetTags.GetAggregatedTags();

	FAggregatorEvaluateParameters EvaluationParameters;
	EvaluationParameters.SourceTags = SourceTags;
	EvaluationParameters.TargetTags = TargetTags;
	
	float MaxHealth = 0.f;
	GetCapturedAttributeMagnitude(FKnockOutHealthCaptures::Get().MaxHealthTotalDef, Spec, EvaluationParameters, MaxHealth);
	MaxHealth = FMath::Max(MaxHealth, 0.0f);

	float HealthPercent = 0.f;
	GetCapturedAttributeMagnitude(FKnockOutHealthCaptures::Get().KnockOutHealthPercentDef, Spec, EvaluationParameters, HealthPercent);
	HealthPercent = FMath::Clamp(HealthPercent, 0.f, 1.f);

	return MaxHealth * HealthPercent;
}
