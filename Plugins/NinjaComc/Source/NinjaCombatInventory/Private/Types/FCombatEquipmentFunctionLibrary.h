// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Abilities/GameplayAbility.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Types/FCombatIntegrationReflection.h"
#include "UObject/SoftObjectPath.h"

/**
 * Header-only runtime bridge to NinjaInventoryEquipmentFunctionLibrary.
 *
 * Using this class allows us to skip using direct inventory headers or module dependencies,
 * at the cost of an initial overhead during initialization, which should be offset due to caching.
 * 
 * It's safe to use when inventory is not installed, since everything returns nullptr or similar.
 */
struct FCombatEquipmentFunctionLibrary : FCombatIntegrationReflection
{
	/** UNinjaInventoryEquipmentFunctionLibrary */
	static UClass* GetEquipmentFunctionLibraryClass()
	{
		const FString ClassName = TEXT("/Script/NinjaInventoryEquipment.NinjaInventoryEquipmentFunctionLibrary");
		return FSoftClassPath(ClassName).TryLoadClass<UObject>();
	}

	/**
	 * UNinjaInventoryEquipmentFunctionLibrary::GetEquipmentActorForQuery
	 *
	 * <pre>
	 * static AActor* GetEquipmentActorForQuery(
	 *     const AActor* EquipmentOwner,
	 *     const FGameplayTagQuery& EquipmentQuery
	 * );
	 * </pre>
	 */	
	static AActor* GetEquipmentActorForQuery(const AActor* EquipmentOwner, const FGameplayTagQuery& EquipmentQuery)
	{
		if (!IsValid(EquipmentOwner) || EquipmentQuery.IsEmpty())
		{
			return nullptr;
		}

		const UClass* LibraryClass = GetEquipmentFunctionLibraryClass();
		if (!IsValid(LibraryClass))
		{
			return nullptr;
		}
		
		const FName Name = TEXT("GetEquipmentActorForQuery");
		UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (IsValid(Function))
		{
			struct FParams { const AActor* EquipmentOwner; FGameplayTagQuery EquipmentQuery; AActor* Result; };

			FParams Params;
			Params.EquipmentOwner = EquipmentOwner;
			Params.EquipmentQuery = EquipmentQuery;
			Params.Result = nullptr;

			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (IsValid(DefaultObject))
			{
				DefaultObject->ProcessEvent(Function, &Params);
				return Params.Result;
			}
		}
		
		return nullptr;
	}
	
	/**
	 * UNinjaInventoryEquipmentFunctionLibrary::GetEquipmentLevelForActor
	 *
	 * <pre>
	 * static int32 GetEquipmentLevelForActor(
	 *     const AActor* EquipmentActor,
	 *     int32 DefaultLevel
	 * );
	 * </pre>
	 */	
	static int32 GetAvatarForEquipmentActor(const AActor* EquipmentActor, const int32 DefaultLevel)
	{
		if (!IsValid(EquipmentActor))
		{
			return DefaultLevel;
		}

		const UClass* LibraryClass = GetEquipmentFunctionLibraryClass();
		if (!IsValid(LibraryClass))
		{
			return DefaultLevel;
		}
		
		const FName Name = TEXT("GetEquipmentLevelForActor");
		UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (IsValid(Function))
		{
			struct FParams { const AActor* EquipmentActor; int32 DefaultLevel; int32 Result; };

			FParams Params;
			Params.EquipmentActor = EquipmentActor;
			Params.DefaultLevel = DefaultLevel;
			Params.Result = DefaultLevel;

			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (IsValid(DefaultObject))
			{
				DefaultObject->ProcessEvent(Function, &Params);
				return Params.Result;
			}
		}
		
		return DefaultLevel;
	}		
	
	/**
	 * UNinjaInventoryEquipmentFunctionLibrary::GetAvatarForEquipmentActor
	 *
	 * <pre>
	 * static AActor* GetEquipmentActorForQuery(
	 *     const AActor* EquipmentActor,
	 * );
	 * </pre>
	 */	
	static AActor* GetAvatarForEquipmentActor(const AActor* EquipmentActor)
	{
		if (!IsValid(EquipmentActor))
		{
			return nullptr;
		}

		const UClass* LibraryClass = GetEquipmentFunctionLibraryClass();
		if (!IsValid(LibraryClass))
		{
			return nullptr;
		}
		
		const FName Name = TEXT("GetAvatarForEquipmentActor");
		UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (IsValid(Function))
		{
			struct FParams { const AActor* EquipmentActor; AActor* Result; };

			FParams Params;
			Params.EquipmentActor = EquipmentActor;
			Params.Result = nullptr;

			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (IsValid(DefaultObject))
			{
				DefaultObject->ProcessEvent(Function, &Params);
				return Params.Result;
			}
		}
		
		return nullptr;
	}
	
	/**
	 * UNinjaInventoryEquipmentFunctionLibrary::GetAvatarForEquipmentActor
	 *
	 * <pre>
	 * static AActor* GetEquipmentActorForQuery(
	 *     const AActor* EquipmentActor,
	 * );
	 * </pre>
	 */	
	static AActor* GetEfectCauserForEquipment(const AActor* EquipmentActor)
	{
		if (!IsValid(EquipmentActor))
		{
			return nullptr;
		}

		const UClass* LibraryClass = GetEquipmentFunctionLibraryClass();
		if (!IsValid(LibraryClass))
		{
			return nullptr;
		}
		
		const FName Name = TEXT("GetAvatarForEquipmentActor");
		UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (IsValid(Function))
		{
			struct FParams { const AActor* EquipmentActor; AActor* Result; };

			FParams Params;
			Params.EquipmentActor = EquipmentActor;
			Params.Result = nullptr;

			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (IsValid(DefaultObject))
			{
				DefaultObject->ProcessEvent(Function, &Params);
				return Params.Result;
			}
		}
		
		return nullptr;
	}	
	
	/**
	 * UNinjaInventoryEquipmentFunctionLibrary::GetEffectCauserForAbility
	 *
	 * <pre>
	 * static AActor* GetEffectCauserForAbility(
	 *     const UGameplayAbility* Ability,
	 * );
	 * </pre>
	 */	
	static AActor* GetEffectCauserForAbility(const UGameplayAbility* Ability)
	{
		if (!IsValid(Ability))
		{
			return nullptr;
		}

		const UClass* LibraryClass = GetEquipmentFunctionLibraryClass();
		if (!IsValid(LibraryClass))
		{
			return nullptr;
		}
		
		const FName Name = TEXT("GetEffectCauserForAbility");
		UFunction* Function = GetOrCacheFunction(LibraryClass, Name);
		if (IsValid(Function))
		{
			struct FParams { const UGameplayAbility* Ability; AActor* Result; };

			FParams Params;
			Params.Ability = Ability;
			Params.Result = nullptr;

			UObject* DefaultObject = LibraryClass->GetDefaultObject();
			if (IsValid(DefaultObject))
			{
				DefaultObject->ProcessEvent(Function, &Params);
				return Params.Result;
			}
		}
		
		return nullptr;
	}	
};
