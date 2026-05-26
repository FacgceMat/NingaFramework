// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Types/FCombatIntegrationReflection.h"
#include "UObject/SoftObjectPath.h"

/**
 * Header-only runtime bridge to UNinjaFactionFunctionLibrary.
 *
 * Using this class allows us to skip using direct faction headers or module dependencies,
 * at the cost of an initial overhead during initialization, which should be offset due to caching.
 * 
 * It's safe to use when factions is not installed, since everything returns nullptr or similar.
 */
struct FCombatFactionsFunctionLibrary : FCombatIntegrationReflection
{
	/** NinjaFactionFunctionLibrary */
	static UClass* GetFactionsFunctionLibraryClass()
	{
		const FString ClassName = TEXT("/Script/NinjaFactions.NinjaFactionFunctionLibrary");
		return FSoftClassPath(ClassName).TryLoadClass<UObject>();
	}

	/**
	 * UNinjaFactionFunctionLibrary::IsFriendly
	 *
	 * <pre>
	 * static void IsFriendly(
	 *     const AActor* Source,
	 *     const AActor* Target
	 * );
	 * </pre>
	 */
	static bool IsFriendly(const AActor* Source, const AActor* Target)
	{
		if (!IsValid(Source) || !IsValid(Target))
		{
			return false;
		}
		
		const UClass* LibraryClass = GetFactionsFunctionLibraryClass();
		if (!IsValid(LibraryClass))
		{
			return false;
		}		
		
		const FName Name = TEXT("IsFriendly");
		UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (Function)
		{
			struct FParams { const AActor* Source; const AActor* Target; bool ReturnValue; };
			
			FParams Params;
			Params.Source = Source;
			Params.Target = Target;
			Params.ReturnValue = false;
			
			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (!IsValid(DefaultObject))
			{
				return false;
			}			
			
			DefaultObject->ProcessEvent(Function, &Params);
			return Params.ReturnValue;
		}
    	
		return false;
	}
};