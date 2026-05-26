// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "GameplayCueNotify_ParryWindow.generated.h"

class UNiagaraSystem;
class USoundBase;

/**
 * A Gameplay Cue that can be used to represent a parry window.
 */
UCLASS(DisplayName = "Parry Window Cue (Static)")
class NINJACOMBAT_API UGameplayCueNotify_ParryWindow : public UGameplayCueNotify_Static
{
	
	GENERATED_BODY()

public:

	UGameplayCueNotify_ParryWindow();

	// -- Begin Gameplay Cue implementation
	virtual void HandleGameplayCue(AActor* MyTarget, EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters) override;
	// -- End Gameplay Cue implementation

protected:

	/** Socket name used in the combat mesh to attach the parry window .*/
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Window Notify")
	FName SocketName;
	
	/** Particles played to notify the parry window. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Window Notify")
	TObjectPtr<UNiagaraSystem> Particles;

	/** Sound played to notify the parry window. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Parry Window Notify")
	TObjectPtr<USoundBase> Sound;
	
	/**
	 * Handles the execution of the Parry Window notify.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintPure, Category = "NBS|Combat|Cues|Parry Window")
	void HandleParryWindow(AActor* MyTarget, const FGameplayCueParameters& Parameters) const;

	/**
	 * Plays the particles assigned to this cue.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "NBS|Combat|Cues|Parry Window")
	virtual void PlayParticles(USkeletalMeshComponent* CombatMesh) const;

	/**
	 * Plays the sound assigned to this cue.
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "NBS|Combat|Cues|Parry Window")
	virtual void PlaySound(USkeletalMeshComponent* CombatMesh) const;
	
};
