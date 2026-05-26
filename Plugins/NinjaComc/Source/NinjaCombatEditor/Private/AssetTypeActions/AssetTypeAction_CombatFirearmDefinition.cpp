// Ninja Bear Studio Inc., all rights reserved.
#include "AssetTypeActions/AssetTypeAction_CombatFirearmDefinition.h"

#include "NinjaCombatEditor.h"
#include "Data/NinjaCombatFirearmDataAsset.h"

FText FAssetTypeAction_CombatFirearmDefinition::GetName() const
{
	return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_FirearmDefinition_Title", "Firearm Definition");
}

uint32 FAssetTypeAction_CombatFirearmDefinition::GetCategories()
{
	return FNinjaCombatEditorModule::GetCombatAssetsCategory();
}

FColor FAssetTypeAction_CombatFirearmDefinition::GetTypeColor() const
{
	return FColor(106, 117, 94);
}

FText FAssetTypeAction_CombatFirearmDefinition::GetAssetDescription(const FAssetData& AssetData) const
{
	return NSLOCTEXT("AssetTypeActions", "AssetTypeActions_FirearmDefinition_Description", 
		"Data Asset that defines a Firearm. It includes relevant details such as fire rate, spread and so on.");
}

UClass* FAssetTypeAction_CombatFirearmDefinition::GetSupportedClass() const
{
	return UNinjaCombatFirearmDataAsset::StaticClass();
}

const TArray<FText>& FAssetTypeAction_CombatFirearmDefinition::GetSubMenus() const
{
	static const TArray SubMenus
	{
		NSLOCTEXT("AssetTypeActions", "AssetTypeActions_NinjaCombatSubMenu", "Ninja Combat")
	};

	return SubMenus;
}
