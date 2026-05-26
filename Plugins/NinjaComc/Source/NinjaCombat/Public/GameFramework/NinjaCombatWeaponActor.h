// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/NinjaCombatWeaponCosmeticsComponent.h"
#include "GameFramework/Actor.h"
#include "Interfaces/CombatMeleeInterface.h"
#include "Interfaces/CombatProjectileProviderInterface.h"
#include "Interfaces/CombatRangedInterface.h"
#include "Interfaces/CombatWeaponInterface.h"
#include "NinjaCombatWeaponActor.generated.h"

class UAudioComponent;
class UCameraShakeBase;
class UGameplayEffect;
class UMeshComponent;
class UNiagaraComponent;
class UNiagaraSystem;
class USoundBase;
class UNinjaCombatCosmeticsComponent;

/**
 * Base implementation for a Weapon.
 */
UCLASS(Abstract)
class NINJACOMBAT_API ANinjaCombatWeaponActor : public AActor, public ICombatWeaponInterface,
	public ICombatMeleeInterface, public ICombatRangedInterface, public ICombatProjectileProviderInterface
{
	
	GENERATED_BODY()

public:

	static FName SceneRootName;
	static FName WeaponCosmeticsName;
	
	ANinjaCombatWeaponActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// -- Begin Actor implementation
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	// -- End Actor implementation
	
	// -- Begin Weapon implementation
	virtual AActor* GetWeaponOwner_Implementation() const override;
	virtual FGameplayTagContainer GetWeaponTags_Implementation() const override;
	// -- End Weapon implementation

	// -- Begin Melee interface
	virtual UMeshComponent* GetMeleeMesh_Implementation() const override;
	virtual TSubclassOf<UGameplayEffect> GetHitEffectClass_Implementation() const override;
	virtual bool GetDamage_Implementation(float& OutDamage) const override;
	virtual bool GetPoiseConsumption_Implementation(float& OutPoiseConsumption) const override;
	virtual float GetHitEffectLevel_Implementation() const override;
	virtual float GetMeleeHitPhysicalStrength_Implementation() const override { return PhysicalStrengthOnMeleeHit; }
	virtual TArray<UNiagaraComponent*> GetAttackTrails_Implementation() const override;
	virtual void StartMeleeTrailsCosmetics_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) override;
	virtual void StopMeleeTrailsCosmetics_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) override;
	virtual void HandleMeleeDamageCosmetics_Implementation(const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const override;
	// -- End Melee interface
	
	// -- Begin Ranged interface
	virtual UMeshComponent* GetProjectileSourceMesh_Implementation(FName SocketName) const override;
	virtual bool GetProjectileClass_Implementation(TSubclassOf<AActor>& OutProjectileClass) const override;
	// -- End Ranged interface

	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Weapon Actor")
	FCombatMeleeTrailsCosmetics GetMeleeTrailParameters(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const;
	
protected:

	/** Mesh used for melee scans. */
	UPROPERTY()
	TObjectPtr<UMeshComponent> MeleeScanMesh;

	/** Mesh used to launch projectiles from. */
	UPROPERTY()
	TObjectPtr<UMeshComponent> ProjectileSourceMesh;
	
	/** Tags used to identify this weapon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", Replicated)
	FGameplayTagContainer WeaponTags;

	/** Gameplay Effect applied on Melee Hits. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<UGameplayEffect> MeleeHitEffectClass;

	/** Level to apply the Melee Hit Gameplay Effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	float MeleeHitEffectLevel;

	/** Informs if this instance overrides the melee damage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (InlineEditConditionToggle))
	bool bOverridesMeleeDamage;

	/** Particle component used to play melee trail cosmetics. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<UNiagaraComponent> MeleeTrails;

	/** Particle component used to play impact trail cosmetics. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<UNiagaraComponent> ImpactTrails;
	
	/** Audio component used to play melee attack sounds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<UAudioComponent> MeleeAttackAudio;
	
	/** Audio component used to play melee hit impact sounds. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components")
	TObjectPtr<UAudioComponent> MeleeImpactHitAudio;
	
	/**
	 * Sets the Melee Damage in the Damage Gameplay Effect used by this weapon.
	 *
	 * The amount of damage applied by the Gameplay Effect can be defined by a backing attribute,
	 * such as the "Base Damage", but depending on the game design, it could also be defined
	 * by the weapon itself, using this property.
	 *
	 * In that case, the damage is set to the Gameplay Effect, via a "Set By Caller Magnitude".
	 * For that, the gameplay effect must be prepared with the "Combat.Data.Damage" data name.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (EditCondition = "bOverridesMeleeDamage"))
	float MeleeDamage;

	/** Informs if this instance overrides the poison consumption. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (InlineEditConditionToggle))
	bool bOverridesPoisonConsumption;

	/**
	 * Sets the Poison Consumption in the Damage Gameplay Effect used by this weapon.
	 *
	 * The amount of poise consumed by the Gameplay Effect can be defined by a backing attribute,
	 * such as the "Poise Consumption", but depending on the game design, it could also be defined
	 * by the weapon itself, using this property.
	 *
	 * In that case, the damage is set to the Gameplay Effect, via a "Set By Caller Magnitude".
	 * For that, the gameplay effect must be prepared with the "Combat.Data.PoiseConsumption" data name.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (EditCondition = "bOverridesPoisonConsumption"))
	float PoiseConsumption;

	/**
	 * Physical strength applied from this weapon, on a melee hit.
	 *
	 * This is only relevant when used in conjunction with Physical Animations, which can
	 * be achieved, for example, by using the Combat Physical Animation Component.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	float PhysicalStrengthOnMeleeHit;
	
	/** Default Niagara effect used when the weapon performs a melee hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UNiagaraSystem> MeleeImpactParticles;

	/** Default Niagara trail effect used when the weapon performs a melee hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<UNiagaraSystem> MeleeImpactTrailParticles;
	
	/** Default Sound asset used when the weapon performs a melee hit. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftObjectPtr<USoundBase> MeleeImpactSound;

	/** Default Camera shake used on impact. The Cue Magnitude is used as a scale modifier. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TSoftClassPtr<UCameraShakeBase> MeleeImpactShake;

	/**
	 * Overrides the default settings, based on surfaces.
	 * The datatable should have row names based on your physical surfaces.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (RequiredAssetDataTags = "RowStructure=/Script/NinjaCombatCore.CombatImpactCosmeticsTableRow"))
	TObjectPtr<UDataTable> SurfaceImpactTable;
	
	/** An optional projectile class that can be assigned to this weapon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Ranged", meta = (MustImplement = "/Script/NinjaCombat.CombatProjectileInterface"))
	TSubclassOf<AActor> ProjectileClass;
	
	/**
	 * Selects the Melee Impact Particles, compatible with the provided criteria.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Weapon Actor")
	TSoftObjectPtr<UNiagaraSystem> SelectMeleeImpactParticles(const FHitResult& HitResult,
		const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const;

	/**
	 * Selects the Melee Impact Trail Particles, compatible with the provided criteria.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Weapon Actor")
	TSoftObjectPtr<UNiagaraSystem> SelectMeleeImpactTrailParticles(const FHitResult& HitResult,
		const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const;
	
	/**
	 * Selects the Melee Impact Sound, compatible with the provided criteria.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Weapon Actor")
	TSoftObjectPtr<USoundBase> SelectMeleeImpactSound(const FHitResult& HitResult,
		const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const;

	/**
	 * Selects the Melee Impact Camera Shake, compatible with the provided criteria.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Weapon Actor")
	TSoftClassPtr<UCameraShakeBase> SelectMeleeImpactCameraShake(const FHitResult& HitResult,
		const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const;
	
private:
	
	/** Dedicated cosmetic handling, integrated with the Asset Manager. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Components", meta = (AllowPrivateAccess))
	TObjectPtr<UNinjaCombatCosmeticsComponent> WeaponCosmetics;

	/** Function used to reset the audio component position to the original location. */
	UFUNCTION()
	void OnImpactHitAudioFinished();
	
};
