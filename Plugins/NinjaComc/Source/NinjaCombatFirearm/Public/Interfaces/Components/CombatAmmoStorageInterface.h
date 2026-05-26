// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NinjaCombatFirearmDelegates.h"
#include "UObject/Interface.h"
#include "CombatAmmoStorageInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatAmmoStorageInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that stores ammo.
 */
class NINJACOMBATFIREARM_API ICombatAmmoStorageInterface
{
	
	GENERATED_BODY()

public:

	/** 
	 * Provides the total amount of ammo available.
	 * 
	 * @param AmmoQuery			Gameplay Tag Query used to identify the desired ammo.
	 * @return					Total amount of ammo. Zero for invalid/missing queries.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Ammo Storage")
	int32 GetAvailableAmmo(const FGameplayTagQuery& AmmoQuery) const;
	
	/**
	 * Takes a certain amount of ammo from the storage
	 *
	 * @param AmmoQuery			Gameplay Tag Query used to identify the desired ammo.
	 * @param Amount			Amount of ammo to take.
	 * @return					The amount of ammo taken, which could be the amount requested or the maximum available.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Ammo Storage")
	int32 TakeAmmo(const FGameplayTagQuery& AmmoQuery, int32 Amount);
	
	/**
	 * Binds to the Ammo Changed delegate.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Ammo Storage")
	void BindToAvailableAmmoChangedDelegate(const FAvailableAmmoChangedDelegate& Delegate);	
	
	/**
	 * Unbinds from the Ammo Changed delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Ammo Storage")
	void UnbindFromAvailableAmmoChangedDelegate(const UObject* Source);
	
};
