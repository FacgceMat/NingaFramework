// Ninja Bear Studio Inc., all rights reserved.
#include "AssetTypeActions/AssetTypeAction_CombatDefenseDefinition.h"

#include "NinjaCombatEditor.h"
#include "Data/NinjaCombatDefenseDataAsset.h"

FText FAssetTypeAction_CombatDefenseDefinition::GetName() const
{
	return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_DefenseDefinition_Title", "Defense Definition");
}

uint32 FAssetTypeAction_CombatDefenseDefinition::GetCategories()
{
	return FNinjaCombatEditorModule::GetCombatAssetsCategory();
}

FColor FAssetTypeAction_CombatDefenseDefinition::GetTypeColor() const
{
	return FColor(106, 117, 94);
}

FText FAssetTypeAction_CombatDefenseDefinition::GetAssetDescription(const FAssetData& AssetData) const
{
	return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_DefenseDefinition_Description", 
		"Data Asset that defines how damage is mitigated by a combatant.");
}

UClass* FAssetTypeAction_CombatDefenseDefinition::GetSupportedClass() const
{
	return UNinjaCombatDefenseDataAsset::StaticClass();
}

const TArray<FText>& FAssetTypeAction_CombatDefenseDefinition::GetSubMenus() const
{
	static const TArray SubMenus
	{
		NSLOCTEXT("AssetTypeActions", "AssetTypeActions_NinjaCombatSubMenu", "Ninja Combat")
	};

	return SubMenus;
}
