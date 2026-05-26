// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatGameplayAbility.h"
#include "NinjaCombatAnimationAbility.generated.h"

class UAbilityTask_PlayCombatAnimation;
class UAbilityTask_PlayMontageAndWait;
class UNinjaCombatAnimationProvider;

/**
 * A combat ability that plays an Animation.
 */
UCLASS(Abstract)
class NINJACOMBAT_API UNinjaCombatAnimationAbility : public UNinjaCombatGameplayAbility
{
	
	GENERATED_BODY()

public:

	static FName AnimationProviderName;
	
	UNinjaCombatAnimationAbility(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	/**
	 * Plays the Animation Montage at the current Section.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void PlayAnimationMontage();

	/**
	 * Checks if the current animation montage has a given section.
	 * 
	 * The default implementation assumes that the current Animation Task is valid and a subtype of the
	 * version provided by the combat system and used by default, "UAbilityTask_PlayCombatAnimation".
	 *
	 * @param SectionName
	 *		Name of the Montage Section to check. Must be different from NAME_None.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Base Animation Ability")
	virtual bool HasSection(FName SectionName) const;
	
	/**
	 * Moves the current animation montage to a given section.
	 *
	 * Before jumping to a section, it will first check if the section is actually valid in the montage,
	 * which is the equivalent of calling "HasSection", so you do not need to check that beforehand.
	 * 
	 * The default implementation assumes that the current Animation Task is valid and a subtype of the
	 * version provided by the combat system and used by default, "UAbilityTask_PlayCombatAnimation".
	 *
	 * @param SectionName
	 *		Name of the Montage Section to jump to. Must be different from NAME_None.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Base Animation Ability")
	virtual void MoveToSection(FName SectionName) const;

	/** 
	 * Sets the next section to play for the current montage.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Base Animation Ability")
	virtual void SetNextSection(FName CurrentName, FName NextName) const;	
	
	/**
	 * Sets the play rate for the montage being currently played.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Base Animation Ability")
	virtual void SetMontagePlayRate(float PlayRate);

	/**
	 * Resets the play rate to the original value.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Base Animation Ability")
	virtual void ResetMontagePlayRate();

protected:

	/** Determines if the cost is checked or commited right away. */
	bool bCommitAbilityBeforePlayingAnimation;
	
	/** Ability task used to play animation montages. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Animation", NoClear)
	TSubclassOf<UAbilityTask_PlayCombatAnimation> AnimationTaskClass;
	
	/** The Provider used to retrieve an appropriate animation for this montage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Animation", Instanced, NoClear, meta = (ShowInnerProperties))
	TObjectPtr<UNinjaCombatAnimationProvider> AnimationProvider;
	
	/**
	 * Determines if the montage will be played as soon as the ability activates.
	 *
	 * You may choose not to do that if you want to have some additional condition to execute
	 * before actually triggering the animation, therefore overriding the default behavior.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Animation")
	bool bPlayMontageWhenActivated;

	/**
	 * Determines if the ability should end/cancel with the Animation Montage.
	 *
	 * Montage events for Completing and Blending Out will result in the Ability being
	 * properly finished and Interruptions or Cancellations will also cancel the ability.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Animation")
	bool bMatchAnimationEnd;
	
	/** 
	 * Determines if the animation should be stopped when the ability ends normally.
	 * If the ability is canceled, then the animation montage will always end.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Animation")
	bool bStopAnimationWhenAbilityEnds;
	
	// -- Begin Gameplay Ability implementation
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void HandleEventReceived_Implementation(FGameplayEventData Payload) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	// -- End Gameplay Ability implementation

	/** The Ability Task used to play the animation. */
	UPROPERTY()
	TObjectPtr<UAbilityTask> AnimationTask;
	
	/**
	 * Handles the initialization of the animation task. It won't be active yet.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	UAbilityTask* InitializeAnimationTask();

	/**
	 * Flexible method to initialize the Montage Task using the provided function and once
	 * initialized, mark as ready to activate so the framework will activate the task.
	 *
	 * Override this if you want to treat scenarios where the task must be reused, such as
	 * a Combo System or an ongoing animation that can reuse the task.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void SetupAndPlayAnimation();

	virtual FName GetSectionName();
	virtual float GetPlayRate();
	virtual float GetRootMotionScale();
	
	/**
	 * Notifies when the animation is ready and about to start playing.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void OnAnimationReady();
	virtual void OnAnimationReady_Implementation() { }
	
	/**
	 * Notifies when the animation starts playing.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void OnAnimationStarted();
	virtual void OnAnimationStarted_Implementation() { }
	
	/**
	 * Notifies when the animation blends in.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void OnAnimationBlendedIn();
	virtual void OnAnimationBlendedIn_Implementation() { }	
	
	/**
	 * Handles a Montage that has been completed.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void OnAnimationFinished();
	virtual void OnAnimationFinished_Implementation();

	/**
	 * Handles a Montage that has been canceled or interrupted.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Base Animation Ability")
	void OnAnimationCancelled();
	virtual void OnAnimationCancelled_Implementation();
	
	virtual bool ShouldCommitAbilityBeforePlayingAnimation() const;
	
};

