// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/HitResult.h"
#include "FCombatFirearmTypes.generated.h"

class AActor;

UENUM(BlueprintType)
enum class EFireWeaponResult : uint8
{
	ShotFired,
	FireEnded,
	Failed
};

UENUM(BlueprintType)
enum class EShootAbilityImplementation : uint8
{
	Projectile,
	HitScan
};

UENUM(BlueprintType)
enum class EAmmoReconciliationStrategy : uint8
{
	/** Ammo is reconciled after each shot. Precise but might be heavy on the network. */
	PerShot,
	
	/** Ammo is reconciled over a pre-defined period of time. Good balance between precision and network cost. */
	OverTime,
	
	/** Ammo is reconciled once fire stops. Might lead to inconsistencies for large ammo clips and latency. */
	CeaseFire
};

UENUM(BlueprintType)
enum class EShootAbilityFireMode : uint8
{
	SingleShot,
	Burst,
	Automatic
};

UENUM(BlueprintType)
enum class ECombatFirearmReloadTrigger  : uint8
{
	Clip,
	Single
};

UENUM(BlueprintType)
enum class EPenetrationResponse : uint8
{
	/** This hit can be discarded. */
	Ignore,
	
	/** The bullet will go through, but it will count towards the penetration limit. */
	Penetrate,
	
	/** A valid hit that does not allow the bullet to go through, regardless of penetration. */
	Block
};

USTRUCT(BlueprintType)
struct NINJACOMBATFIREARM_API FAimPelletResult
{
	GENERATED_BODY()
	
	/** Identifier for this pellet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pellet")
	int32 PelletId = INDEX_NONE;
	
	/** Final rotation for this pellet. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Pellet")
	FRotator AimRotation = FRotator::ZeroRotator;
	
};

USTRUCT(BlueprintType)
struct NINJACOMBATFIREARM_API FAimRequestResult
{
	GENERATED_BODY()
	
	/** /Where the shot originates from logically. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Result")
	FVector SourceLocation = FVector::ZeroVector;

	/** Base aim rotation (useful for single-shot weapons). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Result")
	FRotator BaseAimRotation = FRotator::ZeroRotator;	
	
	/** Pellets and their aim results. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Result")
	TArray<FAimPelletResult> Pellets;
	
	/** Determines if the result is valid. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Result")
	bool bValid = false;
	
};

USTRUCT(BlueprintType)
struct NINJACOMBATFIREARM_API FFireRequestResult
{
	
	GENERATED_BODY()
	
	/** Indicates that this request was processed and fully executed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	bool bSuccessful = false;
	
	/** Informs if the result was obtained from a near blast test. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	bool bNearBlast = false;
	
	/** Shot id that originated this result. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	int32 ShotId = INDEX_NONE;
	
	/** Penetration from the data, or already consumed by other sources. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	float PenetrationPower = 0;
	
	/** Pellet id that originated this result. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	int32 PelletId = INDEX_NONE;
	
	/** Rotation for the request. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	FRotator AimRotation = FRotator::ZeroRotator;
	
	/** Location where the trace started. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	FVector StartLocation = FVector::ZeroVector;
	
	/** Location where the scan was meant to end. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	FVector EndLocation = FVector::ZeroVector;
	
	/** All hit results from the shot. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Fire Result")
	TArray<FHitResult> HitResults;

	/** Provides the end of the trace, either a successful hit or the limit point. */
	FVector GetTraceEnd() const
	{
		for (const FHitResult& Hit : HitResults)
		{
			if (Hit.bBlockingHit)
			{
				return Hit.ImpactPoint;
			}
		}
		return EndLocation;
	}
	
	/** Returns the first valid hit from the list of successful hits. */
	AActor* GetFirstValidHit() const
	{
		for (const FHitResult& Hit : HitResults)
		{
			if (Hit.bBlockingHit && Hit.HasValidHitObjectHandle())
			{
				return Hit.GetActor();
			}
		}
		return nullptr;
	}
	
	/** Appends all valid hit results to the array. */
	void AppendValidHitResults(TArray<FHitResult>& OngoingResults) const
	{
		for (const FHitResult& Hit : HitResults)
		{
			if (Hit.bBlockingHit && Hit.HasValidHitObjectHandle())
			{
				OngoingResults.Add(Hit);
			}
		}
	}
};