// Ninja Bear Studio Inc., all rights reserved.
#include "AssetTypeActions/AssetTypeAction_CombatDamageDefinition.h"

#include "NinjaCombatEditor.h"
#include "Data/NinjaCombatDamageDataAsset.h"

FText FAssetTypeAction_CombatDamageDefinition::GetName() const
{
	return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_DamageDefinition_Title", "Damage Definition");
}

uint32 FAssetTypeAction_CombatDamageDefinition::GetCategories()
{
	return FNinjaCombatEditorModule::GetCombatAssetsCategory();
}

FColor FAssetTypeAction_CombatDamageDefinition::GetTypeColor() const
{
	return FColor(106, 117, 94);
}

FText FAssetTypeAction_CombatDamageDefinition::GetAssetDescription(const FAssetData& AssetData) const
{
	return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_DamageDefinition_Description", 
		"Data Asset that defines how damage is handled by a combatant.");
}

UClass* FAssetTypeAction_CombatDamageDefinition::GetSupportedClass() const
{
	return UNinjaCombatDamageDataAsset::StaticClass();
}

const TArray<FText>& FAssetTypeAction_CombatDamageDefinition::GetSubMenus() const
{
	static const TArray SubMenus
	{
		NSLOCTEXT("AssetTypeActions", "AssetTypeActions_NinjaCombatSubMenu", "Ninja Combat")
	};

	return SubMenus;
}
