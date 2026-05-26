// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_KnockedDown.h"

#include "NinjaCombatTags.h"
#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"

UCombatEffect_KnockedDown::UCombatEffect_KnockedDown()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	
	FInheritedTagContainer MyTags;
	MyTags.Added.AddTagFast(Tag_Combat_State_KnockedDown);
	MyTags.Added.AddTagFast(Tag_Combat_Effect_Cancel_Regeneration_Health);
	MyTags.Added.AddTagFast(Tag_Combat_Effect_Cancel_Regeneration_Magic);
	MyTags.Added.AddTagFast(Tag_Combat_Effect_Cancel_Regeneration_Stamina);
	
	UTargetTagsGameplayEffectComponent* AssetTags = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>("TargetTags");
	AssetTags->SetAndApplyTargetTagChanges(MyTags);
	GEComponents.Add(AssetTags);
}
