// Ninja Bear Studio Inc., all rights reserved.
#include "NinjaCombatEditor.h"

#include "AssetToolsModule.h"
#include "AssetTypeActions/AssetTypeAction_CombatDamageDefinition.h"
#include "AssetTypeActions/AssetTypeAction_CombatDefenseDefinition.h"
#include "AssetTypeActions/AssetTypeAction_CombatFirearmDefinition.h"

#define LOCTEXT_NAMESPACE "FNinjaCombatEditorModule"

EAssetTypeCategories::Type FNinjaCombatEditorModule::CombatAssetsCategory;

void FNinjaCombatEditorModule::StartupModule()
{
	IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();
	CombatAssetsCategory = AssetTools.RegisterAdvancedAssetCategory(FName(TEXT("NinjaBearStudio")), LOCTEXT("NinjaBearStudioAssetsCategory", "Ninja Bear Studio"));
	{
		RegisterAssetTypeActions(AssetTools, MakeShared<FAssetTypeAction_CombatDefenseDefinition>());
		RegisterAssetTypeActions(AssetTools, MakeShared<FAssetTypeAction_CombatDamageDefinition>());
		RegisterAssetTypeActions(AssetTools, MakeShared<FAssetTypeAction_CombatFirearmDefinition>());
	}	
}

void FNinjaCombatEditorModule::ShutdownModule()
{
	if (const FAssetToolsModule* AssetToolsModule = FModuleManager::GetModulePtr<FAssetToolsModule>("AssetTools"))
	{
		for (TSharedPtr<IAssetTypeActions>& AssetAction : CreatedAssetTypeActions)
		{
			AssetToolsModule->Get().UnregisterAssetTypeActions(AssetAction.ToSharedRef());
		}
	}
    
	CreatedAssetTypeActions.Empty();	
}

#undef LOCTEXT_NAMESPACE
IMPLEMENT_MODULE(FNinjaCombatEditorModule, NinjaCombatEditor)