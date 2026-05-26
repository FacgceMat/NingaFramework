// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Runtime/Launch/Resources/Version.h"
#include "View/MVVMViewModelContextResolver.h"
#include "NinjaCombatViewModelResolver.generated.h"

/**
 * A resolver that correctly instantiates view models from the Ninja Combat UI.
 * Compatible with any ViewModel extending the base "NinjaCombatViewModel" class.
 */
UCLASS(DisplayName = "Combat Resolver")
class NINJACOMBATUI_API UNinjaCombatViewModelResolver : public UMVVMViewModelContextResolver
{
	
	GENERATED_BODY()

public:

	// -- Begin Context Resolver implementation
	virtual UObject* CreateInstance(const UClass* ExpectedType, const UUserWidget* UserWidget, const UMVVMView* View) const override;
	// -- End Context Resolver implementation
	
#if WITH_EDITOR && (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 3))
	
	virtual bool DoesSupportViewModelClass(const UClass* Class) const override;
	
#endif
};
