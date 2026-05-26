// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "GameFramework/Actor.h"
#include "Types/FCombatIntegrationReflection.h"
#include "UObject/SoftObjectPath.h"

/**
 * Header-only runtime bridge to NinjaInventoryFunctionLibrary.
 *
 * Using this class allows us to skip using direct inventory headers or module dependencies,
 * at the cost of an initial overhead during initialization, which should be offset due to caching.
 * 
 * It's safe to use when inventory is not installed, since everything returns nullptr or similar.
 */
struct FCombatInventoryFunctionLibrary : FCombatIntegrationReflection
{
	/** UNinjaInventoryFunctionLibrary */
	static UClass* GetInventoryFunctionLibraryClass()
	{
		const FString ClassName = TEXT("/Script/NinjaInventory.NinjaInventoryFunctionLibrary");
		return FSoftClassPath(ClassName).TryLoadClass<UObject>();
	}
	
	/**
	 * UNinjaInventoryFunctionLibrary::ObserveItemStacksByQuery
	 *
	 * <pre>
	 * static void ObserveItemStacksByQuery(
	 *     AActor* InventoryOwner,
	 *     const FGameplayTagQuery& ItemQuery,
	 *     UObject* Observer,
	 *     FName FunctionName
	 * );
	 * </pre>
	 */
	static void ObserveItemStacksByQuery(AActor* InventoryOwner, const FGameplayTagQuery& ItemQuery, UObject* Observer, const FName& CallbackFunctionName)
    {
    	if (!IsValid(InventoryOwner) || !IsValid(Observer) || CallbackFunctionName.IsNone() || ItemQuery.IsEmpty())
    	{
    		return;
    	}

    	const UClass* LibraryClass = GetInventoryFunctionLibraryClass();
    	if (!IsValid(LibraryClass))
    	{
    		return;
    	}

		const FName Name = TEXT("ObserveItemStacksByQuery");
    	UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
    	if (IsValid(Function))
    	{
    		// Must match the function signature exactly.
    		struct FParams { AActor* InventoryOwner; FGameplayTagQuery ItemQuery; UObject* Observer; FName FunctionName; };

    		FParams Params;
    		Params.InventoryOwner = InventoryOwner;
    		Params.ItemQuery = ItemQuery;
    		Params.Observer = Observer;
    		Params.FunctionName = CallbackFunctionName;

    		UObject* DefaultObject = LibraryClass->GetDefaultObject();
    		if (!IsValid(DefaultObject))
    		{
    			return;
    		}

    		DefaultObject->ProcessEvent(Function, &Params);
    	}
    }
	
	/**
	 * UNinjaInventoryFunctionLibrary::StopObservingItemStacks
	 *
	 * <pre>
	 * static void StopObservingItemStacks(
	 *     AActor* InventoryOwner,
	 *     UObject* Observer
	 * );
	 * </pre>
	 */
	static void StopObservingItemStacks(AActor* InventoryOwner, UObject* Observer)
    {
    	if (!IsValid(InventoryOwner) || !IsValid(Observer))
    	{
    		return;
    	}

    	const UClass* LibraryClass = GetInventoryFunctionLibraryClass();
    	if (!IsValid(LibraryClass))
    	{
    		return;
    	}

		const FName Name = TEXT("StopObservingItemStacks");
    	UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
    	if (IsValid(Function))
    	{
    		struct FParams { AActor* InventoryOwner; UObject* Observer; };

    		FParams Params;
    		Params.InventoryOwner = InventoryOwner;
    		Params.Observer = Observer;

    		UObject* DefaultObject = LibraryClass->GetDefaultObject();
    		if (!IsValid(DefaultObject))
    		{
    			return;
    		}

    		DefaultObject->ProcessEvent(Function, &Params);
    	}
    }
	
	/**
	 * UNinjaInventoryFunctionLibrary::TryTakeFromStacksSmallerFirst
	 * 
	 * <pre>
	 * static int32 TryTakeFromStacksSmallerFirst(
	 *     AActor* InventoryOwner,
	 *     FGameplayTagQuery ItemQuery,
	 *     int32 Amount
	 * );
	 * </pre>
	 */
	static int32 TryTakeFromStacksSmallerFirst(const AActor* InventoryOwner, const FGameplayTagQuery& ItemQuery, const int32 Amount)
    {
    	if (!IsValid(InventoryOwner) || ItemQuery.IsEmpty() || Amount <= 0)
    	{
    		return 0;
    	}

    	const UClass* LibraryClass = GetInventoryFunctionLibraryClass();
    	if (!IsValid(LibraryClass))
    	{
    		return 0;
    	}

		const FName Name = TEXT("TryTakeFromStacksSmallerFirst");
    	UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (IsValid(Function))
    	{
			struct FParams { const AActor* InventoryOwner; FGameplayTagQuery ItemQuery; int32 Amount; int32 ReturnValue; };

			FParams Params;
			Params.InventoryOwner = InventoryOwner;
			Params.ItemQuery = ItemQuery;
			Params.Amount = Amount;
			Params.ReturnValue = 0;

			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (!IsValid(DefaultObject))
			{
				return 0;
			}

			DefaultObject->ProcessEvent(Function, &Params);
			return Params.ReturnValue;
    	}
		
		return 0;
    }
	
	/**
	 * UNinjaInventoryFunctionLibrary::ComputeFlattenedTotalStackFromQuery
	 * 
	 * <pre>
	 * static int32 ComputeFlattenedTotalStackFromQuery(
	 *     AActor* InventoryOwner,
	 *     const FGameplayTagQuery& ItemQuery
	 * );
	 * </pre> 
	 */
	static int32 ComputeFlattenedTotalStackFromQuery(const AActor* InventoryOwner, const FGameplayTagQuery& AmmoQuery)
    {
    	if (!IsValid(InventoryOwner) || AmmoQuery.IsEmpty())
    	{
    		return 0;
    	}

    	const UClass* LibraryClass = GetInventoryFunctionLibraryClass();
    	if (!IsValid(LibraryClass))
    	{
    		return 0;
    	}
		
		const FName Name = TEXT("ComputeFlattenedTotalStackFromQuery");
    	UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
    	if (IsValid(Function))
    	{
    		struct FParams { const AActor* InventoryOwner; FGameplayTagQuery ItemQuery; int32 Result; };

    		FParams Params;
    		Params.InventoryOwner = InventoryOwner;
    		Params.ItemQuery = AmmoQuery;
    		Params.Result = 0;

    		UObject* DefaultObject = LibraryClass->GetDefaultObject();
    		if (IsValid(DefaultObject))
    		{
    			DefaultObject->ProcessEvent(Function, &Params);
    			return Params.Result;
    		}
    	}
		
		return 0;
    }
};
