// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_Mitigation.h"

#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"

UCombatEffect_Mitigation::UCombatEffect_Mitigation()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;
	
	FInheritedTagContainer TagContainer;
	TagContainer.AddTag(Tag_Combat_Effect_Mitigation);
	
	UAssetTagsGameplayEffectComponent* AssetTags = CreateDefaultSubobject<UAssetTagsGameplayEffectComponent>("TargetTags");
	AssetTags->SetAndApplyAssetTagChanges(TagContainer);
	GEComponents.Add(AssetTags);
	
	AddModifier(UNinjaCombatAttributeSet::GetHealthAttribute(), Tag_Combat_Data_Mitigation_Health);
	AddModifier(UNinjaCombatAttributeSet::GetStaminaAttribute(), Tag_Combat_Data_Mitigation_Stamina);
	AddModifier(UNinjaCombatAttributeSet::GetMagicAttribute(), Tag_Combat_Data_Mitigation_Mana);
	AddModifier(UNinjaCombatAttributeSet::GetAbsorptionAttribute(), Tag_Combat_Data_Mitigation_Absorption);
}

void UCombatEffect_Mitigation::AddModifier(const FGameplayAttribute& Attribute, const FGameplayTag& DataTag)
{
	if (!Attribute.IsValid() || !DataTag.IsValid())
	{
		return;
	}
	
	FSetByCallerFloat SetByCallerFloat;
	SetByCallerFloat.DataTag = DataTag;
	
	FGameplayModifierInfo Modifier;
	Modifier.Attribute = Attribute;
	Modifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCallerFloat);
	Modifier.ModifierOp = EGameplayModOp::AddBase;
	
	Modifiers.Add(Modifier);
	AttributeToDataTagMap.Add(Attribute, DataTag);
}
