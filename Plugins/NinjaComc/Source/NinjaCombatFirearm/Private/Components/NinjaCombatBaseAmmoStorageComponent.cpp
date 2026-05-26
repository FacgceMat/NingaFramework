// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatBaseAmmoStorageComponent.h"

UNinjaCombatBaseAmmoStorageComponent::UNinjaCombatBaseAmmoStorageComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
}

int32 UNinjaCombatBaseAmmoStorageComponent::GetAvailableAmmo_Implementation(const FGameplayTagQuery& AmmoQuery) const
{
	checkNoEntry();
	return 0;
}

int32 UNinjaCombatBaseAmmoStorageComponent::TakeAmmo_Implementation(const FGameplayTagQuery& AmmoQuery, int32 Amount)
{
	checkNoEntry();
	return 0;
}

void UNinjaCombatBaseAmmoStorageComponent::BindToAvailableAmmoChangedDelegate_Implementation(const FAvailableAmmoChangedDelegate& Delegate)
{
	OnAvailableAmmoChanged.AddUnique(Delegate);
}

void UNinjaCombatBaseAmmoStorageComponent::UnbindFromAvailableAmmoChangedDelegate_Implementation(const UObject* Source)
{
	OnAvailableAmmoChanged.RemoveAll(Source);
}
