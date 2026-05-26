// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatFactionDamageEvaluator.h"

#include "GameFramework/Actor.h"
#include "Types/FCombatFactionsFunctionLibrary.h"

UNinjaCombatFactionDamageEvaluator::UNinjaCombatFactionDamageEvaluator()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	bCancelFriendlyDamage = true;
	bDisableFriendlyDamage = true;
}

bool UNinjaCombatFactionDamageEvaluator::ShouldCancelDamage_Implementation(const float Damage, const AActor* Instigator,
	const AActor* Target, const FGameplayTagContainer SourceTags, const FGameplayTagContainer TargetTags) const
{
	if (bCancelFriendlyDamage)
	{
		// If the target is friendly, then cancel damage.  
		return FCombatFactionsFunctionLibrary::IsFriendly(Instigator, Target);
	}
	return false;
}

float UNinjaCombatFactionDamageEvaluator::ModifyDamage_Implementation(const float Damage, const AActor* Instigator,
	const AActor* Target, const FGameplayTagContainer SourceTags,const FGameplayTagContainer TargetTags) const
{
	if (bDisableFriendlyDamage)
	{
		// If the target is friendly, then zero the damage.
		if (FCombatFactionsFunctionLibrary::IsFriendly(Instigator, Target))
		{
			return 0.f;
		}
	}
	return Damage;
}
