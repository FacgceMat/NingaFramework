// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_WaitingForConfirmation.generated.h"

class UTargetTagsGameplayEffectComponent;

/**
 * Indicates that the combat system is waiting for input confirmation.
 * 
 * This is usually the case for certain Cast Abilities, and knowing this can help deciding
 * if certain inputs should trigger their original actions, like a primary attack, or send
 * the confirmation to the Ability System Component.
 */
UCLASS()
class NINJACOMBAT_API UCombatEffect_WaitingForConfirmation : public UGameplayEffect
{
	
	GENERATED_BODY()
	
public:
	
	UCombatEffect_WaitingForConfirmation();

protected:
	
	/** All tags added to the owner. */
	UPROPERTY(EditDefaultsOnly, Category = "Combat Effect")
	FGameplayTagContainer TagsToAdd;

	/** Gameplay Effect component responsible for applying the configured target tags. */
	UPROPERTY()
	TObjectPtr<UTargetTagsGameplayEffectComponent> TargetTagsComponent;

	/** 
	 * Rebuilds the target tags component from the current TagsToAdd container. 
	 * 
	 * You need to call this whenever you change "TagsToAdd". Both (changes and refresh)
	 * would usually happen in the constructor of a subclass.
	 */
	void RefreshTargetTagsComponent();
	
};