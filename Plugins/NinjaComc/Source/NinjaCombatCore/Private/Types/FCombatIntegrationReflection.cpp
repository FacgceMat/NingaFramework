// Ninja Bear Studio Inc., all rights reserved.
#include "Types/FCombatIntegrationReflection.h"
#include "UObject/SoftObjectPath.h"

static TMap<const UClass*, TMap<FName, UFunction*>> GFunctionCache;

TMap<const UClass*, TMap<FName, UFunction*>>& FCombatIntegrationReflection::GetFunctionCache()
{
	return GFunctionCache;
}

UFunction* FCombatIntegrationReflection::GetOrCacheFunction(const UClass* OwningClass, const FName FunctionName)
{
	if (!OwningClass || FunctionName.IsNone())
	{
		return nullptr;
	}
	
	TMap<FName, UFunction*>& PerClass = GetFunctionCache().FindOrAdd(OwningClass);
	if (UFunction** Found = PerClass.Find(FunctionName))
	{
		return *Found;
	}
	
	UFunction* Function = OwningClass->FindFunctionByName(FunctionName);
	PerClass.Add(FunctionName, Function);
	return Function;
}	
