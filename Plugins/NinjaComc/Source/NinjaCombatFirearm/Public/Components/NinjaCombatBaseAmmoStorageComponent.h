// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interfaces/Components/CombatAmmoStorageInterface.h"
#include "NinjaCombatBaseAmmoStorageComponent.generated.h"

/**
 * Base Ammo Storage Component that can be used as a base to switch between different implementations.
 */
UCLASS(Abstract)
class NINJACOMBATFIREARM_API UNinjaCombatBaseAmmoStorageComponent : public UActorComponent, public ICombatAmmoStorageInterface
{

	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable)
	FAvailableAmmoChangedDelegateMCDelegate OnAvailableAmmoChanged;	
	
	UNinjaCombatBaseAmmoStorageComponent();

	// -- Begin Ammo Storage implementation
	virtual int32 GetAvailableAmmo_Implementation(const FGameplayTagQuery& AmmoQuery) const override;
	virtual int32 TakeAmmo_Implementation(const FGameplayTagQuery& AmmoQuery, int32 Amount) override;
	virtual void BindToAvailableAmmoChangedDelegate_Implementation(const FAvailableAmmoChangedDelegate& Delegate) override;
	virtual void UnbindFromAvailableAmmoChangedDelegate_Implementation(const UObject* Source) override;
	// -- End Ammo Storage implementation	
	
};
