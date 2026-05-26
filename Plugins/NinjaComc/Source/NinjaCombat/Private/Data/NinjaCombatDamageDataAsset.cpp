// Ninja Bear Studio Inc., all rights reserved.
#include "Data/NinjaCombatDamageDataAsset.h"

#include "Damage/Cosmetics/DamageCosmetics_CosmeticsInterface.h"
#include "Damage/Outcomes/DamageOutcome_DamageSense.h"
#include "Damage/Outcomes/DamageOutcome_Death.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UNinjaCombatDamageDataAsset::UNinjaCombatDamageDataAsset()
{
	bEnableRagdollOnDeath = false;
	LifespanOnDeath = 2.f;
	DeathTimeLimit = 10.f; 
	
	// Only add default damage data if we are not using the CDO.
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		// Only add default outcomes if we have an empty array (new instance).
		if (DamageOutcomes.Num() == 0)
		{
			AddDefaultOutcome<UDamageOutcome_Death>();
			AddDefaultOutcome<UDamageOutcome_DamageSense>();
		}
		
		// Only add default cosmetics if we have an empty array (new instance).
		if (DamageCosmetics.Num() == 0)
		{
			AddDefaultCosmetic<UDamageCosmetics_CosmeticsInterface>();
		}
	}	
}

#if WITH_EDITOR
EDataValidationResult UNinjaCombatDamageDataAsset::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	for (int32 Index = 0; Index < DamageOutcomes.Num(); ++Index)
	{
		const TObjectPtr<UNinjaCombatDamageOutcome>& Outcome = DamageOutcomes[Index];
		if (!Outcome)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Index"), Index);

			Context.AddError(FText::Format(NSLOCTEXT("DamageDataAsset", "NullOutcome", "DamageOutcomes contains an empty entry at index {Index}. Remove unused slots."), Args));
			Result = EDataValidationResult::Invalid;
		}
	}

	for (int32 Index = 0; Index < DamageCosmetics.Num(); ++Index)
	{
		const TObjectPtr<UNinjaCombatDamageCosmetics>& Cosmetic = DamageCosmetics[Index];
		if (!Cosmetic)
		{
			FFormatNamedArguments Args;
			Args.Add(TEXT("Index"), Index);

			Context.AddError(FText::Format(NSLOCTEXT("DamageDataAsset", "NullCosmetic", "DamageCosmetics contains an empty entry at index {Index}. Remove unused slots."), Args));
			Result = EDataValidationResult::Invalid;
		}
	}

	return Result;
}
#endif