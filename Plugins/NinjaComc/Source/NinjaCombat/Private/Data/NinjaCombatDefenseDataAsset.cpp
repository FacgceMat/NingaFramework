// Ninja Bear Studio Inc., all rights reserved.
#include "Data/NinjaCombatDefenseDataAsset.h"

#include "NinjaCombatTags.h"
#include "Damage/Mitigation/DamageMitigation_Absorption.h"
#include "Damage/Mitigation/DamageMitigation_Armor.h"
#include "Damage/Mitigation/DamageMitigation_Block.h"
#include "Damage/Mitigation/DamageMitigation_Defense.h"
#include "Damage/Mitigation/DamageMitigation_Invulnerability.h"
#include "Damage/Mitigation/DamageMitigation_ModifierInterface.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UNinjaCombatDefenseDataAsset::UNinjaCombatDefenseDataAsset()
{
	// Only add default damage data if we are not using the CDO.
	if (!HasAnyFlags(RF_ClassDefaultObject))
	{
		// Create a default mitigation pipeline considered the "default". 
		if (MitigationPipeline.Num() == 0)
		{
			AddDefaultMitigation<UDamageMitigation_Invulnerability>();
			AddDefaultMitigation<UDamageMitigation_ModifierInterface>();
			AddDefaultMitigation<UDamageMitigation_Block>();
			AddDefaultMitigation<UDamageMitigation_Defense>();
			AddDefaultMitigation<UDamageMitigation_Armor>();
			AddDefaultMitigation<UDamageMitigation_Absorption>();			
		}
	}
}

#if WITH_EDITOR
EDataValidationResult UNinjaCombatDefenseDataAsset::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	TSet<FGameplayTag> SeenTags;

	for (int32 Index = 0; Index < MitigationPipeline.Num(); ++Index)
	{
		const TObjectPtr<UNinjaCombatDamageMitigation>& Mitigation = MitigationPipeline[Index];

		FFormatNamedArguments Args;
		Args.Add(TEXT("Index"), Index);
		
		if (!Mitigation)
		{
			Context.AddError(FText::Format(NSLOCTEXT("DefenseDataAsset", "NullMitigation", "Mitigation pipeline contains an empty entry at index {Index}. Remove unused slots."), Args));
			Result = EDataValidationResult::Invalid;
			continue;
		}

		Args.Add(TEXT("Mitigation"), FText::FromString(GetNameSafe(Mitigation)));

		if (!Mitigation->MitigationTag.IsValid())
		{
			Context.AddError(FText::Format(NSLOCTEXT("DefenseDataAsset", "MissingTag", "Mitigation Tag must be set for {Mitigation} (Index {Index})."), Args));
			Result = EDataValidationResult::Invalid;
			continue;
		}

		Args.Add(TEXT("Tag"), FText::FromString(Mitigation->MitigationTag.ToString()));

		if (SeenTags.Contains(Mitigation->MitigationTag))
		{
			Context.AddError(FText::Format(NSLOCTEXT("DefenseDataAsset", "DuplicateTag", "Duplicate Mitigation Tag {Tag} found on {Mitigation} (Index {Index})."), Args));
			Result = EDataValidationResult::Invalid;
			continue;
		}

		SeenTags.Add(Mitigation->MitigationTag);
	}

	return Result;
}
#endif
