// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "Engine/EngineTypes.h"
#include "Types/FCombatFirearmTypes.h"
#include "NinjaCombatFirearmDataAsset.generated.h"

#define COMBAT_FIREARM_DATA_ASSET_NAME		TEXT("FirearmData")

class AActor;
class UDataTable;
class UGameplayEffect;
class UNiagaraSystem;
class USoundBase;

/**
 * Parameters used to execute the shoot ability.
 */
UCLASS()
class NINJACOMBATFIREARM_API UNinjaCombatFirearmDataAsset : public UPrimaryDataAsset
{
	
	GENERATED_BODY()
	
public:
	
	static const FPrimaryAssetType DataAssetType;
	
	// -- Begin Primary Data Asset implementation
	virtual FPrimaryAssetId GetPrimaryAssetId() const override;
	// -- End Primary Data Asset implementation		
	
	/** Implementation for the ability, allowing projectile or hit-scan versions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm")
	EShootAbilityImplementation Implementation = EShootAbilityImplementation::HitScan;

	/** Fire mode determining repetition and at what point the ability automatically ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm")
	EShootAbilityFireMode FireMode = EShootAbilityFireMode::Automatic;
	
	/** Collision channel used by hit-scan and near-blast (if applicable). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm", meta = (EditCondition = "Implementation == EShootAbilityImplementation::HitScan", EditConditionHides))
	TEnumAsByte<ECollisionChannel> HitScanChannel = ECC_Visibility;
	
	/** Actor class for the projectile, when implementation is set to "Projectile". */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm", meta = (EditCondition = "Implementation == EShootAbilityImplementation::Projectile", EditConditionHides, MustImplement = "/Script/NinjaCombat.CombatProjectileInterface"))
	TSubclassOf<AActor> ProjectileClass = nullptr;
	
	/** The fire rate expressed in projectiles per second. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Operation", meta = (ClampMin = 0, UIMin = 0))
	float FireRate = 5.f;
	
	/** How many pellets are shot. You can use this for something like a shotgun. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Operation", meta = (ClampMin = 1, UIMin = 1))
	int32 PelletsPerShot = 1;
	
	/** How many shots are fired per burst, before the ability automatically ends. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Operation", meta = (EditCondition = "FireMode == EShootAbilityFireMode::Burst", ClampMin = 2, UIMin = 2))
	int32 BurstSize = 2;

	/** 
	 * Penetration power considered when the projectile hits something.
	 * 
	 * This is automatically used against Ninja Combat's Physical Materials, which
	 * are extended to provide a Penetration Resistance matched against this value.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Operation", meta = (ClampMin = 0, UIMin = 0))
	float PenetrationPower = 0.f;

	/** Gameplay Tag that identifies the type of ammo for this weapon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo")
	FGameplayTagQuery AmmoQuery = FGameplayTagQuery::EmptyQuery;
	
	/** Maximum ammo this weapon can hold (clip size, heat cap, fuel capacity). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (ClampMin = 0, UIMin = 0))
	int32 AmmoLimit = 0;

	/** Initial ammo when the weapon is spawned or equipped. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Ammo", meta = (ClampMin = 0, UIMin = 0))
	int32 InitialAmmo = 0;
	
	/** Reload behavior for this firearm. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reload")
	ECombatFirearmReloadTrigger ReloadMode = ECombatFirearmReloadTrigger::Clip;	
	
	/** Amount of ammo granted per reload event. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reload", meta = (EditCondition = "ReloadMode == ECombatFirearmReloadTrigger::Single", UIMin = 1, ClampMin = 1))
	int32 AmmoAdded = 1;
	
	/** Optional section name used for looping single-shell reloads. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reload", meta = (EditCondition = "ReloadMode == ECombatFirearmReloadTrigger::Single"))
	FName ReloadLoopSection = TEXT("Loop");

	/** Optional section name played after single reload completes. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reload", meta = (EditCondition = "ReloadMode == ECombatFirearmReloadTrigger::Single"))
	FName ReloadEndSection = TEXT("End");
	
	/** A value in that determines the precision of each shot, in [0, 1] range (1 = perfect precision). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Precision", meta = (ClampMin = 0, ClampMax = 1, UIMin = 0, UIMax = 1))
	float Precision = 1.0;

	/**
	 * The angular spread (in degrees) for pellets fired simultaneously.
	 * Only relevant if a weapon is firing more than one pellet per shot (i.e. a "shotgun").
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Precision", meta = (EditCondition = "PelletsPerShot > 1", EditConditionHides, Units = "Degrees"))
	float SpreadAngle = 0.f;
	
	/**
	 * Spread applied to precision after each shot (lowers its value, reducing precision).
	 * Reference values: Pistols: 0.0f to 0.01f; Assault Rifles: 0.02f to 0.05f; Machine Guns: 0.05f to 0.1f
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Precision", meta = (ClampMin = 0, UIMin = 0))
	float SpreadFactor = 0.035f;
	
	/** Maximum spread that to avoid infinite degradation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Precision", meta = (ClampMin = 0, UIMin = 0))
	float MaxSpreadFactor = 0.12f;
	
	/** Maximum distance for a projectile in unreal units. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Precision", meta = (ClampMin = 0, UIMin = 0))
	float EffectiveDistance = 10000.f;	
	
	/** Base damage dealt by a single pellet. Applied automatically by the default Gameplay Effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage", meta = (ClampMin = 0))
	float BasePelletDamage = 10.f;
	
	/** Gameplay effect applied when the target is hit by projectile/hit-scan. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Damage")
	TSubclassOf<UGameplayEffect> DamageEffectClass;
	
	/** Enables a near-blast zone directly in front of the muzzle (shotgun behavior). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Near Blast")
	bool bEnableNearBlast = false;

	/** Radius used for the near-blast sphere scan, in unreal units. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Near Blast", meta = (EditCondition = "bEnableNearBlast", ClampMin = 0, UIMin = 0))
	float NearBlastRadius = 150.f;
	
	/** Directional check for near blast in degrees. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Near Blast", meta = (EditCondition = "bEnableNearBlast", ClampMin = 0, ClampMax = 180, Units = "Degrees"))
	float NearBlastAngle = 90.f;
	
	/** Socket used to anchor effects and sounds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Muzzle")
	FName MuzzleSocketName = TEXT("sMuzzle");

	/** Niagara system for the cue. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Muzzle")
	TObjectPtr<UNiagaraSystem> MuzzleParticles = nullptr;
	
	/** Sound asset for the cue. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Muzzle")
	TObjectPtr<USoundBase> MuzzleSound = nullptr;
	
	/** A table where each row is named after a surface and provides cosmetics for the impact. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Impacts", meta = (RequiredAssetDataTags = "RowStructure=/Script/NinjaCombatCore.CombatImpactCosmeticsTableRow"))
	TObjectPtr<UDataTable> ImpactTable = nullptr;
	
	/** Default row used, when no surface is provided by the hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Impacts")
	FName DefaultRowName = TEXT("Default");
	
	UNinjaCombatFirearmDataAsset();
	
#if WITH_EDITOR

	// -- Begin Editor implementation
	virtual bool CanEditChange(const FProperty* InProperty) const override;
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
	// -- End Editor implementation
	
#endif	
};
