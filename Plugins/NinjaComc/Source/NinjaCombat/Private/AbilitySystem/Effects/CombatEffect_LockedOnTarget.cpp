// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_LockedOnTarget.h"

#include "NinjaCombatTags.h"
#include "GameplayEffectComponents/AssetTagsGameplayEffectComponent.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UCombatEffect_LockedOnTarget::UCombatEffect_LockedOnTarget()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	
	FInheritedTagContainer TagsToApply;
	TagsToApply.Added.AddTagFast(Tag_Combat_State_LockedOnTarget);
	
	UTargetTagsGameplayEffectComponent* GrantedTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>("GrantedTags");
	GrantedTags->SetAndApplyTargetTagChanges(TagsToApply);
	GEComponents.Add(GrantedTags);	
}
