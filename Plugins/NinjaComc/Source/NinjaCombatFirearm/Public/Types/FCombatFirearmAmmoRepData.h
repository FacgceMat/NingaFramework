// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "FCombatFirearmAmmoRepData.generated.h"

USTRUCT()
struct FCombatFirearmAmmoRepData
{
	
	GENERATED_BODY()

	/** Returns the authoritative remaining ammo. */
	uint16 GetAmmo() const { return Ammo; }

	/** Sequence used to force replication and reconciliation. */
	uint8 GetAmmoSequenceId() const { return AmmoSequenceId; }

	/** True if there is at least one ammo unit remaining. */
	bool HasAmmo() const { return Ammo > 0; }

	/** Sets ammo to an explicit value (authoritative only). */
	void SetAmmo(const uint16 NewAmmo)
	{
		if (Ammo == NewAmmo)
		{
			return;
		}

		Ammo = NewAmmo;
		AmmoSequenceId++;
	}

	/** Consumes a single ammo unit if possible. */
	bool ConsumeAmmo()
	{
		if (Ammo == 0)
		{
			return false;
		}

		Ammo--;
		AmmoSequenceId++;
		return true;
	}

	/** Refills ammo to a specific value (reload, grant, correction). */
	void RefillAmmo(const uint16 NewAmmo)
	{
		SetAmmo(NewAmmo);
	}

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
	{
		Ar << Ammo;
		Ar << AmmoSequenceId;

		bOutSuccess = true;
		return true;
	}

	/** Remaining ammo units (authoritative). */
	UPROPERTY()
	uint16 Ammo = 0;

	/** Incremented whenever ammo changes to force replication. */
	UPROPERTY()
	uint8 AmmoSequenceId = 0;
	
};

template<>
struct TStructOpsTypeTraits<FCombatFirearmAmmoRepData> : TStructOpsTypeTraitsBase2<FCombatFirearmAmmoRepData>
{
	enum
	{
		WithNetSerializer = true,
		WithCopy = true
	};
};
