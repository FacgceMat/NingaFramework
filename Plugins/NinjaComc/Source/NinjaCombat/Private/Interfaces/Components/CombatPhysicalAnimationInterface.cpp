// Ninja Bear Studio Inc., all rights reserved.
#include "Interfaces/Components/CombatPhysicalAnimationInterface.h"

bool ICombatPhysicalAnimationInterface::IsReactingToImpact_Implementation() const
{
	const UActorComponent* Self = Cast<UActorComponent>(this);
	return Execute_GetImpactReactionTimeLeft(Self) > 0.f;
}

bool ICombatPhysicalAnimationInterface::ShouldReactToImpact_Implementation(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context) const
{
	return true;
}
