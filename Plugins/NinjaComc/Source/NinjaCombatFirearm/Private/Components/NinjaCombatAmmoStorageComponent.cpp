// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatAmmoStorageComponent.h"

#include "GameFramework/Actor.h"
#include "Net/UnrealNetwork.h"

UNinjaCombatAmmoStorageComponent::UNinjaCombatAmmoStorageComponent()
{
}

void UNinjaCombatAmmoStorageComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME_CONDITION(ThisClass, StoredAmmo, COND_OwnerOnly);
}

void UNinjaCombatAmmoStorageComponent::BeginPlay()
{
	Super::BeginPlay();
	InitializeAmmo();
}

int32 UNinjaCombatAmmoStorageComponent::GetAvailableAmmo_Implementation(const FGameplayTagQuery& AmmoQuery) const
{
	for (const FCombatAmmoStorage& Storage : StoredAmmo)
	{
		if (Storage.AmmoTags.MatchesQuery(AmmoQuery))
		{
			return Storage.AmountAvailable;
		}
	}
	return 0;
}

void UNinjaCombatAmmoStorageComponent::InitializeAmmo()
{
	if (!GetOwner() || !GetOwner()->HasAuthority())
	{
		return;
	}
	
	StoredAmmo.Reset();
	StoredAmmo.Reserve(InitialAmmo.Num());
	
	for (const FCombatAmmoStorage& Initial : InitialAmmo)
	{
		if (Initial.AmmoTags.IsValid() && Initial.AmountAvailable > 0)
		{
			FCombatAmmoStorage& Storage = StoredAmmo.AddDefaulted_GetRef();
			Storage.AmmoTags = Initial.AmmoTags;
			Storage.AmountAvailable = Initial.AmountAvailable;
		}
	}
	
	BroadcastAndSynchronizeAmmo();
}

int32 UNinjaCombatAmmoStorageComponent::TakeAmmo_Implementation(const FGameplayTagQuery& AmmoQuery, const int32 Amount)
{
	if (!GetOwner()->HasAuthority())
	{
		return 0;
	}
	
	if (AmmoQuery.IsEmpty() || Amount <= 0)
	{
		return 0;
	}

	int32 Remaining = Amount;
	int32 Taken = 0;

	for (FCombatAmmoStorage& Storage : StoredAmmo)
	{
		if (Remaining <= 0)
		{
			break;
		}

		if (!Storage.AmmoTags.MatchesQuery(AmmoQuery))
		{
			continue;
		}

		const int32 AmountToTake = FMath::Min(Storage.AmountAvailable, Remaining);
		if (AmountToTake <= 0)
		{
			continue;
		}

		Storage.AmountAvailable -= AmountToTake;
		Remaining -= AmountToTake;
		Taken += AmountToTake;
	}

	BroadcastAndSynchronizeAmmo();
	return Taken;
}

bool UNinjaCombatAmmoStorageComponent::AddAmmo(const FGameplayTagQuery& AmmoQuery, const int32 Amount)
{
	if (AmmoQuery.IsEmpty() || Amount <= 0)
	{
		return false;
	}
	
	if (!GetOwner()->HasAuthority())
	{
		return false;
	}

	bool bChanged = false;
	for (FCombatAmmoStorage& Storage : StoredAmmo)
	{
		if (Storage.AmmoTags.MatchesQuery(AmmoQuery))
		{
			Storage.AmountAvailable += Amount;
			bChanged = true;
			break;
		}
	}
	
	if (bChanged)
	{
		BroadcastAndSynchronizeAmmo();
	}
	
	return bChanged;
}

void UNinjaCombatAmmoStorageComponent::OnRep_StoredAmmo()
{
	BroadcastAndSynchronizeAmmo();
}

void UNinjaCombatAmmoStorageComponent::BroadcastAndSynchronizeAmmo()
{
	for (FCombatAmmoStorage& Ammo : StoredAmmo)
	{
		if (Ammo.AmountAvailable != Ammo.LastAmountAvailable)
		{
			OnAvailableAmmoChanged.Broadcast(Ammo.AmmoTags, Ammo.AmountAvailable);
			Ammo.LastAmountAvailable = Ammo.AmountAvailable;
		}
	}
}