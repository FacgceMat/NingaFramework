// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "FCombatAmmoStorage.generated.h"

/** 
 * Simple representation of an ammo storage.
 */
USTRUCT(BlueprintType)
struct FCombatAmmoStorage
{
	
	GENERATED_BODY()
	
	/** Tags that define which ammo queries match this storage slot. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo Storage")
	FGameplayTagContainer AmmoTags = FGameplayTagContainer::EmptyContainer;
	
	/** Amount of ammo currently available. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo Storage")
	int32 AmountAvailable = 0;

	/** Last amount, before broadcasting changes. */
	UPROPERTY(NotReplicated)
	int32 LastAmountAvailable = 0;
	
	friend bool operator==(const FCombatAmmoStorage& A, const FCombatAmmoStorage& B)
		{ return A.AmmoTags == B.AmmoTags; }

	friend bool operator!=(const FCombatAmmoStorage& A, const FCombatAmmoStorage& B)
		{ return !(A == B); }
	
};