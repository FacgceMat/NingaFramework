// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

/**
 * Base struct for reflection-based integrations.
 */
struct NINJACOMBATCORE_API FCombatIntegrationReflection
{

protected:
	
    static TMap<const UClass*, TMap<FName, UFunction*>>& GetFunctionCache();
    static UFunction* GetOrCacheFunction(const UClass* OwningClass, FName FunctionName);
	
};