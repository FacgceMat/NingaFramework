 // Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_Damage.h"

#include "NinjaCombatTags.h"
#include "AbilitySystem/Effects/CombatEffect_Dead.h"
#include "AbilitySystem/Effects/Executions/CombatExecution_Damage.h"
#include "GameplayEffectComponents/AdditionalEffectsGameplayEffectComponent.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"

FName UCombatEffect_Damage::AssetTagsName = "AssetTags";
FName UCombatEffect_Damage::AdditionalEffectsName = "AdditionalEffects";

UCombatEffect_Damage::UCombatEffect_Damage(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FGameplayEffectExecutionDefinition& DamageExecution = Executions.AddDefaulted_GetRef();
	DamageExecution.CalculationClass = UCombatExecution_Damage::StaticClass();
	
	AssetTags = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>(AssetTagsName);
	GEComponents.Add(AssetTags);

	AdditionalEffects = CreateDefaultSubobject<UAdditionalEffectsGameplayEffectComponent>(AdditionalEffectsName);
	AdditionalEffects->bOnApplicationCopyDataFromOriginalSpec = true;
	GEComponents.Add(AdditionalEffects);

	AddAdditionalEffect(UCombatEffect_Dead::StaticClass());
}

 UAssetTagsGameplayEffectComponent* UCombatEffect_Damage::GetAssetTagsComponent() const
 {
	return AssetTags;
 }

 UAdditionalEffectsGameplayEffectComponent* UCombatEffect_Damage::GetAdditionalEffectsComponent() const
 {
	return AdditionalEffects;
 }

 void UCombatEffect_Damage::AddAssetTags(const FGameplayTag& Tag) const
{
	FInheritedTagContainer MyTags;
	MyTags.Added.AddTagFast(Tag);
	AssetTags->SetAndApplyAssetTagChanges(MyTags);	
}

void UCombatEffect_Damage::AddAdditionalEffect(const TSubclassOf<UGameplayEffect>& EffectClass) const
{
	FConditionalGameplayEffect& AdditionalEffect = AdditionalEffects->OnApplicationGameplayEffects.AddDefaulted_GetRef();
	AdditionalEffect.EffectClass = EffectClass;
}
