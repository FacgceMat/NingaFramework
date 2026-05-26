// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Cosmetics/DamageCosmetics_PhysicalAnimation.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"
#include "Components/ActorComponent.h"
#include "Interfaces/Components/CombatPhysicalAnimationInterface.h"

UDamageCosmetics_PhysicalAnimation::UDamageCosmetics_PhysicalAnimation()
{
	FilteredSourceTags = FGameplayTagContainer::EmptyContainer;
	FilteredSourceTags.AddTagFast(Tag_Combat_Effect_Damage_Recurring);
	FilteredSourceTags.AddTagFast(Tag_Combat_Effect_Damage_Invulnerable);
	
	FilteredTargetTags = FGameplayTagContainer::EmptyContainer;
	FilteredTargetTags.AddTagFast(Tag_Combat_State_Invulnerable);
}

void UDamageCosmetics_PhysicalAnimation::HandleDamage_Implementation(UActorComponent* DamageManager, const FGameplayCueParameters& Parameters) const
{
	if (!IsValid(DamageManager))
	{
		return;
	}
	
	const FGameplayTagContainer SourceTags = Parameters.AggregatedSourceTags;
	if (SourceTags.HasAnyExact(FilteredSourceTags))
	{
		return;
	}

	const FGameplayTagContainer TargetTags = Parameters.AggregatedTargetTags;
	if (TargetTags.HasAnyExact(FilteredTargetTags))
	{
		return;
	}
	
	UActorComponent* PhysicalAnimationComponent = UNinjaCombatFunctionLibrary::GetPhysicalAnimationComponent(DamageManager->GetOwner());
	if (UNinjaCombatFunctionLibrary::IsValidPhysicalAnimationComponent(PhysicalAnimationComponent))
	{
		const AActor* EffectCauser = Parameters.GetEffectCauser();
		const FGameplayEffectContextHandle& EffectContext = Parameters.EffectContext;
		ICombatPhysicalAnimationInterface::Execute_HandleImpact(PhysicalAnimationComponent, EffectCauser, EffectContext);	
	}
}
