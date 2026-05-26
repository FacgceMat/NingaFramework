// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_Riposte.h"

#include "NinjaCombatTags.h"

UCombatAbility_Riposte::UCombatAbility_Riposte(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_Riposte);
	SetInitialTags(InitialTags);
	
	ActivationRequiredTags.AddTagFast(Tag_Combat_Opportunity_Riposte);

	bRemoveRiposteEffect = true;
	SuccessfulRiposteEffectLevel = 1.f;
}

void UCombatAbility_Riposte::HandleMeleeGameplayEffectApplied_Implementation(const UNinjaCombatMeleeScan* MeleeScan,
	const FHitResult& HitResult, const TArray<FActiveGameplayEffectHandle>& Handles)
{
	Super::HandleMeleeGameplayEffectApplied_Implementation(MeleeScan, HitResult, Handles);

	if (IsValid(SuccessfulRiposteEffectClass))
	{
		const bool bAppliedMeleeEffect = Handles.Num() > 0
			&& Handles.ContainsByPredicate([](const FActiveGameplayEffectHandle& Handle)
				{ return Handle.WasSuccessfullyApplied(); }); 

		if (bAppliedMeleeEffect)
		{
			const float ValidLevel = FMath::Max(SuccessfulRiposteEffectLevel, 1.f);
			BP_ApplyGameplayEffectToOwner(SuccessfulRiposteEffectClass, ValidLevel);
		}
	}
}

