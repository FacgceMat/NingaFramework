// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Engine/HitResult.h"
#include "Templates/SubclassOf.h"
#include "NinjaCombatWeaponCosmeticsComponent.generated.h"

class UAudioComponent;
class UCameraShakeBase;
class UNiagaraComponent;
class UNiagaraSystem;

/**
 * Input data for the trails used during a melee scan.
 */
USTRUCT(BlueprintType)
struct FCombatMeleeTrailsCosmetics
{
	
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	TObjectPtr<const AActor> Source = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	FGameplayTagContainer SourceTags = FGameplayTagContainer::EmptyContainer;

	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	FGameplayTagContainer TargetTags = FGameplayTagContainer::EmptyContainer;

	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	FName TrailSocketPrefix = NAME_None;
	
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	FName TrailBeginParameterName = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	FName TrailEndParameterName = NAME_None;

	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	TArray<TObjectPtr<UNiagaraComponent>> MeleeTrailComponents;
	
	UPROPERTY(BlueprintReadOnly, Category = "Cosmetics Parameter")
	TObjectPtr<UAudioComponent> AudioComponent;
	
};

/**
 * Input data for the component when handling impacts.
 */
USTRUCT(BlueprintType)
struct FCombatImpactCosmetics
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TObjectPtr<const AActor> Source = nullptr;

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TObjectPtr<const APawn> Instigator = nullptr;
	
	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	FHitResult HitResult = FHitResult();

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	FGameplayTagContainer SourceTags = FGameplayTagContainer::EmptyContainer;

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	FGameplayTagContainer TargetTags = FGameplayTagContainer::EmptyContainer;

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TSoftObjectPtr<UNiagaraSystem> ImpactParticles;

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TSoftObjectPtr<UNiagaraSystem> TrailParticles;
	
	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TSoftObjectPtr<USoundBase> Sound;

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TSoftClassPtr<UCameraShakeBase> CameraShake;
	
	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TObjectPtr<UNiagaraComponent> NiagaraComponent;
	
	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TObjectPtr<UNiagaraComponent> ImpactTrailComponent;

	UPROPERTY(BlueprintReadWrite, Category = "Cosmetics Parameter")
	TObjectPtr<UAudioComponent> AudioComponent;
	
};

/**
 * Utility component that will handle cosmetics and can be reused by all participants.
 */
UCLASS(Blueprintable, ClassGroup = NinjaCombat, meta = (BlueprintSpawnableComponent))
class NINJACOMBAT_API UNinjaCombatCosmeticsComponent : public UActorComponent
{
	
	GENERATED_BODY()

public:

	UNinjaCombatCosmeticsComponent();

	// -- Begin Actor Component implementation
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// -- End Actor Component implementation
	
	/**
	 * Activates Melee Scan cosmetics - Particles and Sounds, based on the parameters.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	virtual void StartMeleeScanCosmetics(const FCombatMeleeTrailsCosmetics& Parameters);

	/**
	 * Deactivates ongoing Melee Scan cosmetics.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	virtual void StopMeleeScanCosmetics(bool bImmediately = false);
	
	/**
	 * Handles cosmetics represented by soft pointers.
	 *
	 * It follows the signature for both Melee and Projectile impacts, so it can be used in
	 * any situation where VFX or SFX must be played to represent a hit.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	virtual void HandleImpactDamageCosmetics(const FCombatImpactCosmetics& Parameters);

protected:

	/**
	 * Deactivates melee trails automatically, at the end of the scan.
	 * These are commonly active during the entire duration of the scan.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	bool bDeactivateMeleeTrails = true;

	/**
	 * Deactivates impact trails automatically, at the end of the scan.
	 * These are commonly deactivated automatically (i.e. "blood trails").
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	bool bDeactivateImpactTrails = false;

	/**
	 * Forces the reset of melee trails before starting a new attack.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	bool bForceMeleeTrailReset = false;
	
	/** Prefix used to collect the sockets in the mesh for trail positions. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	FName TrailSocketPrefix = TEXT("sScan");
	
	/** Parameter in the VFX for the trail start position. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	FName TrailBeginParameterName = TEXT("StartTrail");

	/** Parameter in the VFX for the trail end position. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	FName TrailEndParameterName = TEXT("EndTrail");

	/**
	 * If set, the component will attempt to set its owner as the data value to the impact effects.
	 * 
	 * This is useful for things like blood impacts that are supposed to notify the owner about collisions,
	 * so it can generate decals and the such. The owner (weapon) must implement INiagaraParticleCallbackHandler.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon Cosmetics")
	FName NiagaraCallbackParameterName = TEXT("user.Data");
	
	/** Mesh used to update the scan trails. */
	UPROPERTY(BlueprintReadOnly, Category = "Weapon Cosmetics")
	TObjectPtr<UMeshComponent> ScanSourceMesh;
	
	/** Melee Trail Components that will be updated during the scan cosmetics. */
	UPROPERTY(BlueprintReadOnly, Category = "Weapon Cosmetics")
	TArray<TObjectPtr<UNiagaraComponent>> MeleeTrailComponents;

	/** Impact Trail Component that will be updated during the scan cosmetics, when something is hit. */
	UPROPERTY(BlueprintReadOnly, Category = "Weapon Cosmetics")
	TObjectPtr<UNiagaraComponent> ImpactTrailComponent;
	
	/**
	 * Finds the mesh that should be used for melee scans.
	 */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	virtual UMeshComponent* FindScanSourceMesh(const AActor* Source) const;
	
	/**
	 * Updates all san trails managed by this component.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void UpdateMeleeScanTrails();
	
	/**
	 * Handles particles for the impact, once it has been loaded.
	 */	
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void HandleImpactParticles(UNiagaraSystem* Particles, const FCombatImpactCosmetics& Parameters) const;

	/**
	 * Handles trail particles for the impact, once it has been loaded.
	 */	
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void HandleImpactTrailParticles(UNiagaraSystem* Particles, const FCombatImpactCosmetics& Parameters) const;
	
	/**
	 * Handles the sound for the impact, once it has been loaded.
	 */	
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void HandleImpactSound(USoundBase* Sound, const FCombatImpactCosmetics& Parameters) const;

	/**
	 * Handles the camera shake, once it has been loaded.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void HandleImpactCameraShake(TSubclassOf<UCameraShakeBase> CameraShakeClass, const FCombatImpactCosmetics& Parameters) const;

	/**
	 * Plays the camera shake ont the provided controller.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	static void PlayCameraShakeOnController(APlayerController* PlayerController, const TSubclassOf<UCameraShakeBase>& CameraShakeClass, float Scale);
	
	/**
	 * Allows further modification of the Niagara Component for the Melee Hit.
	 * This happens on top of the default parameters being set, and before the system activates.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void ModifyImpactParticleComponent(UNiagaraComponent* NiagaraComponent, const FCombatImpactCosmetics& Parameters) const;

	/**
	 * Allows further modification of the Audio Component for the impact.
	 * This happens on top of the default parameters being set, and before the sound plays.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	void ModifyImpactAudioComponent(UAudioComponent* AudioComponent, const FCombatImpactCosmetics& Parameters) const;

	/**
	 * Determines the scale for the Camera Shake.
	 * It can use tags to determine if the shake should be attenuated or boosted.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Components|Impact Cosmetics")
	float GetImpactCameraShakeScale(const FCombatImpactCosmetics& Parameters) const;
	
};
