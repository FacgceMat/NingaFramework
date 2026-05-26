// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "FHitReactionAnimationParameters.generated.h"

/**
 * Parameters used by the Animation Provider to choose the correct hit reaction animation montage.
 *
 * This data structure is meant to be used by a chooser table, in conjunction with the chooser-based
 * Animation Provider. Specifically, in the Hit Reaction Animation montage. 
 */
USTRUCT(BlueprintType)
struct FHitReactionAnimationParameters
{
	
	GENERATED_BODY()

	/**
	 * Strength of the hit received.
	 *
	 * This can come from many things, and it is up to the Ability to define what constitutes
	 * "hit strength". It could be an event magnitude, damage applied, a score system, etc.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")
	float HitStrength = 0.f;

	/**
	 * Angle for the hit reaction.
	 *
	 * This is a final calculated value that defines the direction for the hit reaction to go,
	 * NOT the incoming hit direction. Those things can be different, based on how the ability
	 * or animation provider determines the appropriate hit (i.e. hit location weight versus
	 * attacker location weight).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")	
	float HitAngle = 0.f;

	/**
	 * Informs if the incoming hit was a critical hit.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")
	bool bIsCriticalHit = false;

	/**
	 * Informs if the incoming hit was a staggering hit.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")
	bool bIsStaggeringHit = false;

	/**
	 * Informs if the incoming hit was a fatal hit.
	 *
	 * Even though it is common to have the Hit Reaction and Death Reaction separate,
	 * this parameter is set here to allow the same chooser table to be used for all
	 * hit-related animations, including death reactions.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")
	bool bIsFatalHit = false;

	/**
	 * Name of the bone hit by the attack.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")
	FName BoneName = NAME_None;
	
	/**
	 * Any additional Gameplay Tags that can be used to provide more context to the hit.
	 *
	 * These are usually collected from both the attacker and victim, so it can be used
	 * to trigger different reactions for a sword attack and a rifle bullet, for example.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Hit Reaction Animation Parameters")
	FGameplayTagContainer ContextTags = FGameplayTagContainer::EmptyContainer;
	
};