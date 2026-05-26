// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_FirearmDamage.h"

#include "NinjaCombatFirearmTags.h"
#include "AbilitySystem/Effects/CombatEffect_Dead.h"
#include "AbilitySystem/Effects/Executions/CombatExecution_FirearmDamage.h"
#include "GameplayEffectComponents/AdditionalEffectsGameplayEffectComponent.h"

UCombatEffect_FirearmDamage::UCombatEffect_FirearmDamage(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	// -----
	// Configure the Firearm Damage execution calculation class.
	// -----
	
	FGameplayEffectExecutionDefinition& DamageExecution = Executions.AddDefaulted_GetRef();
	DamageExecution.CalculationClass = UCombatExecution_FirearmDamage::StaticClass();	
	
	// -----
	// Add the Death Effect that will tentatively apply on hit (requires zero health left). 
	// -----
	
	UAdditionalEffectsGameplayEffectComponent* AdditionalEffects = CreateDefaultSubobject<UAdditionalEffectsGameplayEffectComponent>(TEXT("AdditionalEffects"));
	AdditionalEffects->bOnApplicationCopyDataFromOriginalSpec = true;
	
	FConditionalGameplayEffect& AdditionalEffect = AdditionalEffects->OnApplicationGameplayEffects.AddDefaulted_GetRef();
	AdditionalEffect.EffectClass = UCombatEffect_Dead::StaticClass();
	
	GEComponents.Add(AdditionalEffects);
	
	// -----
	// Configure the firearm cue for each hit. 
	// -----
	
	FGameplayEffectCue& HitCue = GameplayCues.AddDefaulted_GetRef();
	HitCue.GameplayCueTags.AddTagFast(Tag_GameplayCue_Combat_Firearm_Hit);
}
