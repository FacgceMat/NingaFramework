// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Actor.h"
#include "UObject/WeakObjectPtrTemplates.h"
#include "GameplayCueNotify_FirearmMuzzle.generated.h"

class AActor;
class UMeshComponent;
class UNiagaraSystem;
class UNinjaCombatFirearmComponent;

/** 
 * Simulates a Firearm Muzzle/burst. This is meant to be added/removed when the weapon opens/ceases fire.
 * It will retrieve the fire rate from the owning weapon and repeat the VFX/SFX matching the interval.
 */
UCLASS(Abstract)
class NINJACOMBATFIREARM_API AGameplayCueNotify_FirearmMuzzle : public AGameplayCueNotify_Actor
{
	
	GENERATED_BODY()

public:

	AGameplayCueNotify_FirearmMuzzle();
	
	// -- Begin Gameplay Cue Notify implementation
	virtual bool OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) override;
	virtual bool OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) override;
	virtual bool Recycle() override;
	// -- End Gameplay Cue Notify implementation
	
	/**
	 * Informs if this cue is running in predicted or authoritative mode.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Cues|Firearm Muzzle")
	bool IsPredicted() const;

	/** 
	 * Provides the weapon actor related to the firearm component.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Cues|Firearm Muzzle")
	const AActor* GetWeapon() const;	
	
	/** 
	 * Provides the Firearm Component provided by the parameters.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Cues|Firearm Muzzle")
	const UNinjaCombatFirearmComponent* GetFirearmComponent() const;

protected:

	virtual bool HasValidData() const;
	virtual void Initialize(const FGameplayCueParameters& Parameters);
	virtual void Cleanup();
	
	/** 
	 * Handles the Firearm Muzzle, including refire.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Cues|Firearm Muzzle")
	void HandleWeaponFire(AActor* MyTarget, FGameplayCueParameters Parameters);
	
	/** 
	 * Checks if this cue should continue to fire.
	 */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "NBS|Combat|Cues|Firearm Muzzle")
	bool ShouldContinueFiring() const;
	
	/** 
	 * Calculates the time we should fire next.
	 */
	UFUNCTION(BlueprintPure, BlueprintCosmetic, Category = "NBS|Combat|Cues|Firearm Muzzle")
	float CalculateNextFireInterval() const;

	/** 
	 * Tries to play Niagara effects configured for this cue. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Cues|Firearm Muzzle")
	void TryPlayParticles(const FTransform& MuzzleTransform);
	
	/** 
	 * Tries to play sound effects configured for this cue. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintCosmetic, Category = "NBS|Combat|Cues|Firearm Muzzle")
	void TryPlaySound(const FTransform& MuzzleTransform);
	
private:
	
	bool bIsFirstShot = true;
	FTimerHandle FireTimerHandle;
	TWeakObjectPtr<const UNinjaCombatFirearmComponent> FirearmComponentPtr;
	TWeakObjectPtr<const AActor> WeaponPtr;
	TWeakObjectPtr<UMeshComponent> WeaponMeshPtr;
	
};
