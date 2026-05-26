// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystem/Interfaces/CombatAnimationTaskInterface.h"
#include "AbilityTask_PlayCombatAnimation.generated.h"

class UAnimInstance;
class USkeletalMeshComponent;

/**
 * Specialized version of the default Play Montage And Wait task.
 */
UCLASS()
class NINJACOMBAT_API UAbilityTask_PlayCombatAnimation : public UAbilityTask_PlayMontageAndWait,
	public ICombatAnimationTaskInterface
{
	
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationReady;
	
	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationStarted;
	
	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationBlendIn;
	
	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationCompleted;

	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationBlendOut;

	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationCancelled;
	
	UPROPERTY(BlueprintAssignable)
	FCombatAnimationEventMCDelegate OnCombatAnimationInterrupted;
	
	// -- Begin Combat Animation Task implementation
	virtual void BindToAnimationReady_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	virtual void BindToAnimationStarted_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	virtual void BindToAnimationBlendIn_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	virtual void BindToAnimationCompleted_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	virtual void BindToAnimationBlendOut_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	virtual void BindToAnimationCancelled_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	virtual void BindToAnimationInterrupted_Implementation(const FCombatAnimationEventDelegate& Delegate) override;
	// -- End Combat Animation Task implementation

	// -- Begin Ability Task implementation
	virtual void Activate() override;
	virtual void OnDestroy(bool bInOwnerFinished) override;
	// -- End Ability Task implementation

	/**
	 * Initializes the combat-specific Animation Montage Task.
	 */
	UFUNCTION(BlueprintCallable, Category="NBS|Combat|Tasks|Play Combat Animation", meta = (DisplayName="PlayCombatMontageAndWait", HidePin = "OwningAbility", DefaultToSelf = "OwningAbility", BlueprintInternalUseOnly = "TRUE"))
	static UAbilityTask_PlayCombatAnimation* CreatePlayCombatAnimationProxy(UGameplayAbility* InOwningAbility,
		FName InTaskInstanceName, UAnimMontage* InMontageToPlay, float InRate = 1.f, FName InStartSection = NAME_None,
		bool bInStopWhenAbilityEnds = true, float InAnimRootMotionTranslationScale = 1.f, float InStartTimeSeconds = 0.f,
		bool bInAllowInterruptAfterBlendOut = false, TSubclassOf<UAbilityTask_PlayCombatAnimation> TaskClass = nullptr);

	/**
	 * Checks if the animation has a section by name.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Play Combat Animation")
	virtual bool HasSection(FName SectionName) const;
	
	/**
	 * Moves the internal animation to a specific section, if applicable.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Play Combat Animation")
	virtual void MoveToSection(FName SectionName);

	/** 
	 * Sets the next section for the current animation.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Play Combat Animation")
	virtual void SetNextSection(FName CurrentSectionName, FName NextSectionName);
	
	/** 
	 * Provides the play rate set for this animation.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Play Combat Animation")
	float GetPlayRate() const;
	
	/**
	 * Sets a new play rate to a montage that is being played.
	 * The original play rate can be reset via "ResetPlayRate".
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Play Combat Animation")
	virtual void SetPlayRate(float NewRate);

	/**
	 * Resets the Montage Play Rate to the initial value set in the Task.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Play Combat Animation")
	virtual void ResetPlayRate() const;
	
protected:

	/** Tracks interruptions due to a forced animation cancellation. */
	bool bAnimationWasCancelled = false;
	
	/**
	 * Reinforces that the animation should be cancelled when the task is destroyed.
	 * 
	 * The destroy method can be called before the ability is actually cancelled,
	 * which leads to scenarios where the ability *is* set to cancel, but the ability
	 * is not marked as ended yet.
	 *
	 * This is a way to reinforce that animations are always finished when the task
	 * playing them is completed. In the combat system that is always the case.
	 */
	bool bAlwaysStopMontageOnDestroy = true;

	/**
	 * Provides the Skeletal Mesh Component for the Gameplay Ability.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Tasks|Play Combat Animation")
	USkeletalMeshComponent* GetCombatMesh() const;
	
	/**
	 * Provides the Animation Instance for the Gameplay Ability.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Tasks|Play Combat Animation")
	UAnimInstance* GetCombatAnimInstance() const;
	
	virtual void PlayAnimation();
	virtual bool StopPlayingAnimationUsingCombatAnimInstance();	
	virtual void UnbindDelegatesFromMontageInstance(FAnimMontageInstance* MontageInstance);
	
	/** Callback function for when the owning Gameplay Ability is cancelled. */
	UFUNCTION()
	virtual void HandleGameplayAbilityCancelled();
	
	/** Forwards the original "Blend In" event to the combat one. */
	UFUNCTION()
	virtual void HandleOriginalAnimationBlendIn();	
	
	/** Forwards the original "Completed" event to the combat one. */
	UFUNCTION()
	virtual void HandleOriginalAnimationCompleted();

	/** Forwards the original "Blend Out" event to the combat one. */
	UFUNCTION()
	virtual void HandleOriginalAnimationBlendOut();

	/** Forwards the original "Canceled" event to the combat one. */
	UFUNCTION()
	virtual void HandleOriginalAnimationCancelled();	

	/** Forwards the original "Interrupted" event to the combat one. */
	UFUNCTION()
	virtual void HandleOriginalAnimationInterrupted();
	
	/** 
	 * Checks if the provided Ability Component is provided by Ninja GAS.
	 * 
	 * If so, we have access to functions that are better suited to play animation montages
	 * on different meshes, which is often the case when we use IK retargeters, GASP, etc.
	 */
	virtual bool IsValidNinjaGASAbilityComponent(const UAbilitySystemComponent* AbilityComponent) const;

	/** 
	 * Checks if the provided animation context has a different target mesh.
	 * If so, it will also check if we can attempt to play it using Ninja GAS.
	 */
	virtual bool ShouldRouteToDifferentMesh(const USkeletalMeshComponent* SkeletalMesh, const UAnimInstance* AnimInstance, const UAbilitySystemComponent* AbilityComponent) const; 	
	
	/** 
	 * Effectively plays an animation montage and returns the length.
	 * 
	 * This can be extended to change the internal play montage mechanism, which by default
	 * attempts to use Ninja GAS via reflection, otherwise falls back to the default ASC.
	 * 
	 * The Ninja GAS variant is capable of correctly playing animation montages for different meshes,
	 * supporting something like GASP. This is something that the default ASC can have trouble with,
	 * as it expects the visible mesh to match the animation instance's owning component.
	 */
	virtual float Internal_PlayMontage(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance);
	
	/** 
	 * Effectively stops the current animation montage.
	 * 
	 * This can be extended to change the internal play montage mechanism, which by default
	 * attempts to use Ninja GAS via reflection, otherwise falls back to the default ASC.
	 * 
	 * The Ninja GAS variant is capable of correctly playing animation montages for different meshes,
	 * supporting something like GASP. This is something that the default ASC can have trouble with,
	 * as it expects the visible mesh to match the animation instance's owning component.
	 */
	virtual void Internal_CurrentMontageStop(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, float OverrideBlendOutTime = -1.0f);
	
	/** 
	 * Immediately jumps to the section.
	 * 
	 * This can be extended to change the internal play montage mechanism, which by default
	 * attempts to use Ninja GAS via reflection, otherwise falls back to the default ASC.
	 * 
	 * The Ninja GAS variant is capable of correctly playing animation montages for different meshes,
	 * supporting something like GASP. This is something that the default ASC can have trouble with,
	 * as it expects the visible mesh to match the animation instance's owning component.
	 */
	virtual void Internal_CurrentMontageJumpToSection(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, FName SectionName);
	
	/** 
	 * Register the next section to play, once the current one ends.
	 * 
	 * This can be extended to change the internal play montage mechanism, which by default
	 * attempts to use Ninja GAS via reflection, otherwise falls back to the default ASC.
	 * 
	 * The Ninja GAS variant is capable of correctly playing animation montages for different meshes,
	 * supporting something like GASP. This is something that the default ASC can have trouble with,
	 * as it expects the visible mesh to match the animation instance's owning component.
	 */	
	virtual void Internal_CurrentMontageSetNextSectionName(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, const FName CurrentSectionName, const FName NextSectionName);

	/** 
	 * Changes the play rate for the current montage.
	 * 
	 * This can be extended to change the internal play montage mechanism, which by default
	 * attempts to use Ninja GAS via reflection, otherwise falls back to the default ASC.
	 * 
	 * The Ninja GAS variant is capable of correctly playing animation montages for different meshes,
	 * supporting something like GASP. This is something that the default ASC can have trouble with,
	 * as it expects the visible mesh to match the animation instance's owning component.
	 */		
	virtual void Internal_CurrentMontageSetPlayRate(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, float PlayRate);
};
