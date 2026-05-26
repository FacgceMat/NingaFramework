// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/NinjaCombatAnimationAbility.h"
#include "CombatAbility_KnockDownRecovery.generated.h"

class UCombatEffect_RecoverFromKnockDown;
/**
 * Handles the recovery from a knocked down state.
 */
UCLASS()
class NINJACOMBAT_API UCombatAbility_KnockDownRecovery : public UNinjaCombatAnimationAbility
{
	
	GENERATED_BODY()

public:

	UCombatAbility_KnockDownRecovery(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	/** 
	 * Checks if the avatar is actually knocked down.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Knock Down Recovery")
	bool IsKnockedDown() const;	
	
protected:

	/** Gameplay effect that removes the knock down state and applies recovery. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Knocked Down Recovery")
	TSubclassOf<UCombatEffect_RecoverFromKnockDown> RecoveryEffectClass;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	/** 
	 * Tries to add optional objects, as actors, to the spec handle context. 
	 */
	static void TryAddOptionalActors(const FGameplayEffectSpecHandle& SpecHandle, const FGameplayEventData* TriggerEventData);
};

