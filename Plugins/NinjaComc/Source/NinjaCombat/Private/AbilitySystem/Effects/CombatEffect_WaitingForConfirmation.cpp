// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_WaitingForConfirmation.h"

#include "GameplayEffectComponents/TargetTagsGameplayEffectComponent.h"
#include "NinjaCombatTags.h"

UCombatEffect_WaitingForConfirmation::UCombatEffect_WaitingForConfirmation()
{
	DurationPolicy = EGameplayEffectDurationType::Infinite;
	
	TagsToAdd.AddTag(Tag_Combat_State_WaitingForConfirmation);
	TagsToAdd.AddTag(Tag_Combat_Input_Block_Movement);

	TargetTagsComponent = CreateDefaultSubobject<UTargetTagsGameplayEffectComponent>(TEXT("TargetTags"));
	GEComponents.Add(TargetTagsComponent);

	RefreshTargetTagsComponent();
}

void UCombatEffect_WaitingForConfirmation::RefreshTargetTagsComponent()
{
	if (!IsValid(TargetTagsComponent))
	{
		return;
	}

	FInheritedTagContainer TargetTags;
	for (const FGameplayTag& Tag : TagsToAdd)
	{
		TargetTags.Added.AddTagFast(Tag);
	}

	TargetTagsComponent->SetAndApplyTargetTagChanges(TargetTags);
}