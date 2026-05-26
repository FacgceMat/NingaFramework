// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "FCombatFirearmRepData.generated.h"

USTRUCT()
struct FCombatFirearmRepData
{
	
	GENERATED_BODY()

	bool WantsToFire() const { return bWantsToFire; }
	bool IsFiring() const { return bIsFiring; }
	uint8 GetFireSequenceId() const { return FireSequenceId; }
	uint8 GetMaxBurst() const { return MaxBurst; }
	float GetFireRate() const { return QuantizedFireRate * 0.1f; }
	float GetServerStartTimeSeconds() const { return QuantizedServerTimeMs * 0.001f; }

	void SetWantsToFire(const bool bNewWantsToFire)
	{
		bWantsToFire = bNewWantsToFire;
		FireSequenceId++;
	}
	
	void OpenFire(const float ServerTimeSeconds, const float FireRate, const uint8 InMaxBurst)
	{
		if (bIsFiring)
		{
			return;
		}

		bIsFiring = true;
		FireSequenceId++;
		MaxBurst = InMaxBurst;
		
		SetFireRate(FireRate);
		SetServerStartTime(ServerTimeSeconds);
	}	

	void CeaseFire()
	{
		if (!bIsFiring)
		{
			return;
		}
		
		bIsFiring = false;
		QuantizedServerTimeMs = 0;
		FireSequenceId++;
	}
	
	void SetFireRate(const float InFireRate)
	{
		const float Clamped = FMath::Clamp(InFireRate, 0.f, 25.5f);
		QuantizedFireRate = static_cast<uint8>(FMath::RoundToInt(Clamped * 10.f));
	}

	void SetServerStartTime(const float ServerTimeSeconds)
	{
		// Wrap every ~65.5 seconds.
		//
		// Since uint16 max value is 65535, and we are storing milliseconds, the maximum representable time
		// is 65.535 seconds. So we wrap this to handle millisecond precision and store the time as uint16.
		//
		QuantizedServerTimeMs = static_cast<uint16>(FMath::Fmod(ServerTimeSeconds, 65.535f) * 1000.f);
	}

	bool NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
	{
		Ar.SerializeBits(&bWantsToFire, 1);
		Ar.SerializeBits(&bIsFiring, 1);
		Ar << FireSequenceId;
		Ar << QuantizedFireRate;
		Ar << MaxBurst;
		Ar << QuantizedServerTimeMs;
		bOutSuccess = true;
		return true;
	}
	
private:
	
	/** Registers the firing intent. */
	UPROPERTY()
	bool bWantsToFire = false;
	
	/** Whether the weapon is currently firing. */
	UPROPERTY()
	bool bIsFiring = false;

	/** Incremented when firing starts, to force replication. */
	UPROPERTY()
	uint8 FireSequenceId = 0;

	/** Quantized fire rate (shots/sec * 10). */
	UPROPERTY()
	uint8 QuantizedFireRate = 0;

	/** 0 = infinite / automatic, otherwise burst size. */
	UPROPERTY()
	uint8 MaxBurst = 0;

	/** Quantized server start time. */
	UPROPERTY()
	uint16 QuantizedServerTimeMs = 0;	
	
};

template<>
struct TStructOpsTypeTraits<FCombatFirearmRepData> : TStructOpsTypeTraitsBase2<FCombatFirearmRepData>
{
	enum
	{
		WithNetSerializer = true,
		WithCopy = true
	};
};