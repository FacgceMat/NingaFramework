// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AssetTypeCategories.h"
#include "IAssetTools.h"
#include "Modules/ModuleManager.h"

class FNinjaCombatEditorModule : public IModuleInterface
{
public:
	
    virtual void StartupModule() override;
    virtual void ShutdownModule() override;
	
	/** Provides the asset categories supported by this editor module. */
	static EAssetTypeCategories::Type GetCombatAssetsCategory()
	{
		return CombatAssetsCategory;
	}	
	
private:
	
	/** Main Ninja Bear Studio category. */
	static EAssetTypeCategories::Type CombatAssetsCategory;	
	
	/** All asset type actions registered by this module. */
	TArray<TSharedPtr<IAssetTypeActions>> CreatedAssetTypeActions;	

	void RegisterAssetTypeActions(IAssetTools& AssetTools, const TSharedRef<IAssetTypeActions>& Action)
	{
		AssetTools.RegisterAssetTypeActions(Action);
		CreatedAssetTypeActions.Add(Action);
	}	
};
