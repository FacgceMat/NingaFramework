// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/CombatEffect_MeleeHit.h"

#include "NinjaCombatTags.h"
#include "AbilitySystem/Effects/Requirements/CombatRequirement_MeleeDamage.h"
#include "GameplayEffectComponents/CustomCanApplyGameplayEffectComponent.h"

UCombatEffect_MeleeHit::UCombatEffect_MeleeHit(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	AddAssetTags(Tag_Combat_Effect_Damage_Melee);

	UCustomCanApplyGameplayEffectComponent* Requirement = CreateDefaultSubobject<UCustomCanApplyGameplayEffectComponent>("Requirement");
	Requirement->ApplicationRequirements.Add(UCombatRequirement_MeleeDamage::StaticClass());
	GEComponents.Add(Requirement);	
}
