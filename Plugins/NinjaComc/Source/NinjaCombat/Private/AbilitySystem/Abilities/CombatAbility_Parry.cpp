// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_Parry.h"

#include "NinjaCombatTags.h"
#include "AbilitySystem/Effects/CombatEffect_ParryHit.h"

UCombatAbility_Parry::UCombatAbility_Parry(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bRemoveRiposteEffect = false;
	SuccessfulParryEffectLevel = 1.f;
	MeleeDamageEffectClass = UCombatEffect_ParryHit::StaticClass();

	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_Parry);
	SetInitialTags(InitialTags);
}

void UCombatAbility_Parry::HandleMeleeGameplayEffectApplied_Implementation(const UNinjaCombatMeleeScan* MeleeScan,
	const FHitResult& HitResult, const TArray<FActiveGameplayEffectHandle>& Handles)
{
	Super::HandleMeleeGameplayEffectApplied_Implementation(MeleeScan, HitResult, Handles);

	if (IsValid(SuccessfulParryEffectClass))
	{
		const bool bAppliedMeleeEffect = Handles.Num() > 0
			&& Handles.ContainsByPredicate([](const FActiveGameplayEffectHandle& Handle)
				{ return Handle.WasSuccessfullyApplied(); }); 

		if (bAppliedMeleeEffect)
		{
			const float ValidLevel = FMath::Max(SuccessfulParryEffectLevel, 1.f);
			BP_ApplyGameplayEffectToOwner(SuccessfulParryEffectClass, ValidLevel);
		}
	}
}
