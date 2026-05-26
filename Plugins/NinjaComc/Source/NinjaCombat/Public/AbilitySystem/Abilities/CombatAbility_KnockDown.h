// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/NinjaCombatContextAnimationAbility.h"
#include "CombatAbility_KnockDown.generated.h"

class UAbilityTask_WaitDelay;
class UAbilityTask_WaitGameplayTagRemoved;
class UAbilityTask_WaitGameplayEvent;
class UCombatEffect_Dead;
class UCombatEffect_KnockedDown;

/**
 * Concrete implementation of an ability that handles the knocked down event.
 */
UCLASS()
class NINJACOMBAT_API UCombatAbility_KnockDown : public UNinjaCombatContextAnimationAbility
{
	
	GENERATED_BODY()
	
public:

	UCombatAbility_KnockDown(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	/** 
	 * Checks if the avatar is already knocked down, based on tags.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Knock Down")
	bool IsAlreadyKnockedDown() const;
	
protected:

	/** Gameplay Attribute that determines the knock down duration. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Knocked Down")
	FGameplayAttribute DurationAttribute;
	
	/** Gameplay effect applied, representing the knocked down state. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Knocked Down")
	TSubclassOf<UCombatEffect_KnockedDown> KnockedDownStateEffectClass;
	
	/** Gameplay applied to trigger the death flow (duration expired). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Knocked Down")
	TSubclassOf<UCombatEffect_Dead> DeadEffectClass;

	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void OnAnimationStarted_Implementation() override;

	/** 
	 * Applies the death effect configured in this ability.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Knock Down")
	void ApplyDeathEffect();
	
	/** 
	 * Removes the Knocked Down State effect, if currently active. Clears the handle.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Knock Down")
	void RemoveKnockedDownStateEffect();	
	
	/** 
	 * Invoked as the duration for this knock down ends. Starts the death flow.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Knock Down")
	void HandleKnockDownDurationEnded();
	
	/** 
	 * Invoked when the Knock Down status effect is removed.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Knock Down")
	void HandleKnockedDownTagRemoved();
	
	/** 
	 * Handles the incoming give up event, which starts the death flow.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Knock Down")
	void HandleGiveUpEvent(FGameplayEventData Payload);
	
private:
	
	float KnockedDownDuration;
	
	FActiveGameplayEffectHandle KnockedDownStateHandle;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitDelay> WaitForDurationTask;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayTagRemoved> KnockedDownTagRemovedTask;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> GiveUpEventTask;
	
};
