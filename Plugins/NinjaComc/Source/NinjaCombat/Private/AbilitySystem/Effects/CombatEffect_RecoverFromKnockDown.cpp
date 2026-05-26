// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_RecoverFromKnockDown.h"

#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "AbilitySystem/Effects/CombatEffect_KnockedDown.h"
#include "AbilitySystem/Effects/Calculations/CombatCalculation_KnockDownRecoveryHealth.h"
#include "GameplayEffectComponents/RemoveOtherGameplayEffectComponent.h"

UCombatEffect_RecoverFromKnockDown::UCombatEffect_RecoverFromKnockDown()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	
	FCustomCalculationBasedFloat CustomCalculationFloat;
	CustomCalculationFloat.CalculationClassMagnitude = UCombatCalculation_KnockDownRecoveryHealth::StaticClass();
	
	FGameplayModifierInfo HealthModifierInfo;
	HealthModifierInfo.Attribute = UNinjaCombatAttributeSet::GetHealthAttribute();
	HealthModifierInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(CustomCalculationFloat);
	HealthModifierInfo.ModifierOp = EGameplayModOp::Override;
	Modifiers.Add(HealthModifierInfo);

	URemoveOtherGameplayEffectComponent* RemovedEffect = CreateDefaultSubobject<URemoveOtherGameplayEffectComponent>("RemovedEffect"); 
	FGameplayEffectQuery& Query = RemovedEffect->RemoveGameplayEffectQueries.AddDefaulted_GetRef();
	Query.EffectDefinition = UCombatEffect_KnockedDown::StaticClass();

	GEComponents.Add(RemovedEffect);
}
