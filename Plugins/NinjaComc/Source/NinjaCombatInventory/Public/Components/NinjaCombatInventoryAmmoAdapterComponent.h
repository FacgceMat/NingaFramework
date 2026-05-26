// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/NinjaCombatBaseAmmoStorageComponent.h"
#include "NinjaCombatInventoryAmmoAdapterComponent.generated.h"

/**
 * Adapts the Ammo Storage to the Ninja Inventory Manager.
 */
UCLASS(ClassGroup=(NinjaCombat), meta=(BlueprintSpawnableComponent))
class NINJACOMBATINVENTORY_API UNinjaCombatInventoryAmmoAdapterComponent : public UNinjaCombatBaseAmmoStorageComponent
{
	
	GENERATED_BODY()

public:

	UNinjaCombatInventoryAmmoAdapterComponent();
	
	// -- Begin Ammo Storage implementation
	virtual int32 GetAvailableAmmo_Implementation(const FGameplayTagQuery& AmmoQuery) const override;
	virtual int32 TakeAmmo_Implementation(const FGameplayTagQuery& AmmoQuery, int32 Amount) override;
	virtual void BindToAvailableAmmoChangedDelegate_Implementation(const FAvailableAmmoChangedDelegate& Delegate) override;
	virtual void UnbindFromAvailableAmmoChangedDelegate_Implementation(const UObject* Source) override;
	// -- End Ammo Storage implementation

protected:
	
	/** Query that covers all ammo item types to be watched by this adapter. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo Storage")
	FGameplayTagQuery AllAmmoTypesQuery;
	
	/** 
	 * Reacts to a change in a stack that represents the ammo tags.
	 */
	UFUNCTION()
	void HandleAmmoStackUpdated(FGameplayTagContainer AmmoTags, int32 Amount);
	
private:
	
	int32 InventoryBindings;
	
};
