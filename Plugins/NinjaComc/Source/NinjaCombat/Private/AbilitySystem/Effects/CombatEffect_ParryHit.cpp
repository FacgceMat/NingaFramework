// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_ParryHit.h"

#include "NinjaCombatTags.h"
#include "AbilitySystem/Effects/CombatEffect_Stagger.h"
#include "AbilitySystem/Effects/Executions/CombatExecution_Damage.h"
#include "AbilitySystem/Effects/Requirements/CombatRequirement_Parry.h"
#include "GameplayEffectComponents/CustomCanApplyGameplayEffectComponent.h"

UCombatEffect_ParryHit::UCombatEffect_ParryHit(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	BaseDamageModifier = 0.f;
	
	AddAssetTags(Tag_Combat_Effect_Damage_Parry);
	AddAdditionalEffect(UCombatEffect_Stagger::StaticClass());

	UCustomCanApplyGameplayEffectComponent* Requirement = CreateDefaultSubobject<UCustomCanApplyGameplayEffectComponent>("Requirement");
	Requirement->ApplicationRequirements.Add(UCombatRequirement_Parry::StaticClass());
	GEComponents.Add(Requirement);

	const int32 DamageIdx = Executions.IndexOfByPredicate([](const FGameplayEffectExecutionDefinition& DamageExecution)
		{ return DamageExecution.CalculationClass == UCombatExecution_Damage::StaticClass(); });

	for (FGameplayEffectExecutionDefinition& DamageExecution : Executions)
	{
		if (DamageExecution.CalculationClass == UCombatExecution_Damage::StaticClass())
		{
			FGameplayEffectExecutionScopedModifierInfo& ModifierInfo = DamageExecution.CalculationModifiers.AddDefaulted_GetRef();
			ModifierInfo.AggregatorType = EGameplayEffectScopedModifierAggregatorType::Transient;
			ModifierInfo.TransientAggregatorIdentifier = Tag_Combat_Data_Damage_Multiplier;
			ModifierInfo.ModifierMagnitude = FGameplayEffectModifierMagnitude(BaseDamageModifier);
			break;
		}
	}
}
