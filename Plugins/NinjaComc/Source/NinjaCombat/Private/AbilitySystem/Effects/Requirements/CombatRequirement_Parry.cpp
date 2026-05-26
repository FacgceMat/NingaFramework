// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Requirements/CombatRequirement_Parry.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"

UCombatRequirement_Parry::UCombatRequirement_Parry(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	ParryAngle = 75.f;
}

bool UCombatRequirement_Parry::CanApplyGameplayEffect_Implementation(const UGameplayEffect* GameplayEffect,
	const FGameplayEffectSpec& Spec, UAbilitySystemComponent* TargetASC) const
{
	checkf(TargetASC, TEXT("Sanity Check: Unexpectedly encountered a null TargetASC"));
	const UAbilitySystemComponent* InstigatorASC = Spec.GetEffectContext().GetInstigatorAbilitySystemComponent();
	
	// The character is dead and cannot be staggered.
	if (IsDead(TargetASC))
	{
		return false;
	}

	if (!AreActorsFacingEachOther(InstigatorASC, TargetASC))
	{
		return false;
	}

	const bool bIsParrying = IsParrying(InstigatorASC, TargetASC);
	return bIsParrying;
}

bool UCombatRequirement_Parry::IsDead(const UAbilitySystemComponent* AbilityComponent) const
{
	return AbilityComponent->HasMatchingGameplayTag(Tag_Combat_State_Dead);
}

bool UCombatRequirement_Parry::IsParrying(const UAbilitySystemComponent* InstigatorASC, const UAbilitySystemComponent* TargetASC) const
{
	return UNinjaCombatFunctionLibrary::ShouldApplyParryEffect(InstigatorASC, TargetASC);
}

bool UCombatRequirement_Parry::AreActorsFacingEachOther(const UAbilitySystemComponent* InstigatorASC, const UAbilitySystemComponent* TargetASC) const
{
	if (!InstigatorASC || !TargetASC)
	{
		return false;
	}
	
	const AActor* Instigator = InstigatorASC->GetAvatarActor();
	const AActor* Target = TargetASC->GetAvatarActor();

	if (!Instigator || !Target)
	{
		return false;
	}

	const FVector ForwardA = Instigator->GetActorForwardVector().GetSafeNormal();
	const FVector ForwardB = Target->GetActorForwardVector().GetSafeNormal();

	// Get direction vectors between actors.
	const FVector DirectionToB = (Target->GetActorLocation() - Instigator->GetActorLocation()).GetSafeNormal();
	const FVector DirectionToA = -DirectionToB; // Equivalent to (ActorA->GetActorLocation() - ActorB->GetActorLocation()).GetSafeNormal();

	// Compute dot products
	const float DotInstigator = FVector::DotProduct(ForwardA, DirectionToB); // ActorA facing ActorB?
	const float DotTarget = FVector::DotProduct(ForwardB, DirectionToA); // ActorB facing ActorA?

	// Convert angle threshold to cosine value.
	const float CosThreshold = FMath::Cos(FMath::DegreesToRadians(ParryAngle));

	// Both actors must be facing each other within the angle threshold.
	return DotInstigator >= CosThreshold && DotTarget >= CosThreshold;
}
