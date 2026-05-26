// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatBaseAmmoStorageComponent.h"
#include "Types/FCombatAmmoStorage.h"
#include "NinjaCombatAmmoStorageComponent.generated.h"

/** 
 * Implements a basic ammo storage for the firearm component.
 */
UCLASS(Blueprintable, ClassGroup = NinjaCombat, meta = (BlueprintSpawnableComponent))
class NINJACOMBATFIREARM_API UNinjaCombatAmmoStorageComponent : public UNinjaCombatBaseAmmoStorageComponent
{
	
	GENERATED_BODY()

public:

	UNinjaCombatAmmoStorageComponent();

	// -- Begin Actor Component implementation
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	// -- End Actor Component implementation
	
	// -- Begin Ammo Storage implementation
	virtual int32 GetAvailableAmmo_Implementation(const FGameplayTagQuery& AmmoQuery) const override;
	virtual int32 TakeAmmo_Implementation(const FGameplayTagQuery& AmmoQuery, int32 Amount) override;
	// -- End Ammo Storage implementation

	/** 
	 * Adds ammo to a storage slot.
	 * 
	 * @param AmmoQuery		Query that identifies the ammo type or slot.
	 * @param Amount		Amount to add to a given slot (zero/negative is ignored).
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Ammo Storage")
	virtual bool AddAmmo(const FGameplayTagQuery& AmmoQuery, int32 Amount);

protected:
	
	/** Initial ammount of ammo stored in this component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo Storage")
	TArray<FCombatAmmoStorage> InitialAmmo;
	
	/** Ammo currently stored in this component. */
	UPROPERTY(ReplicatedUsing = OnRep_StoredAmmo)
	TArray<FCombatAmmoStorage> StoredAmmo;
	
	/**
	 * Initializes the default ammo, so it becomes available to use.
	 */
	virtual void InitializeAmmo();
	
	/** 
	 * Broadcasts all ammo entries that are currently different since last sync.
	 * It will also update the previous value so entries are not synchronized.
	 */
	void BroadcastAndSynchronizeAmmo();
	
	/** 
	 * Handles replication and broadcasts changes in the array. 
	 */
	UFUNCTION()
	virtual void OnRep_StoredAmmo();
	
};
