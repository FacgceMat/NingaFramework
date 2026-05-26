// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_LockedBySource.h"

#include "NinjaCombatTags.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UCombatEffect_LockedBySource::UCombatEffect_LockedBySource()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	
	FInheritedTagContainer TagsToApply;
	TagsToApply.Added.AddTagFast(Tag_Combat_State_LockedBySource);
	
	UTargetTagsGameplayEffectComponent* GrantedTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>("GrantedTags");
	GrantedTags->SetAndApplyTargetTagChanges(TagsToApply);
	GEComponents.Add(GrantedTags);	
}
