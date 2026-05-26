// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "FCombatPhysicalAnimationSettings.generated.h"

/**
 * General Settings for Physical Animations.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FCombatPhysicalAnimationSettings
{
	
	GENERATED_BODY()

	/** Strength applied when it can't be defined from the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float DefaultStrength;

	/** Default reaction time when it can't be defined from the hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float DefaultReactionTime;

	/** Reaction time for attacks received when the simulation is already happening. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float FollowUpReactionTime;
	
	/** Maximum weight applied for the simulation on top of kinematics. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float MaxBlendWeight;

	/** Speed used to interpolate the blend weight back to full kinematics. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float KinematicInterpSpeed;

	// Minimum strength required to trigger a reaction at all
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Physical Animation")
	float MinImpactStrengthThreshold;

	// Maximum strength considered when scaling blend weight
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Physical Animation")
	float MaxImpactStrength;
	
	/** A multiplier used to reduce the strength from attacks, when another hit reaction is being processed. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float ActiveReactionStrengthMultiplier;

	/** Maximum reaction time, to prevent abuse (e.g., multi-hits locking physics for 10+ seconds). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	float MaxReactionTime;
	
	/** Name of the physics profile used for impacts. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	FName ProfileName;
	
	/** Name of the bone where simulation always ends. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	FName BaseBoneName;

	/** Option to replace all bones hit for this one. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings")
	bool bOverrideAllBoneImpacts;

	/**
	 * The "catch-all" bone name used for impacts.
	 *
	 * Useful in scenarios where precise physical reaction is not necessary,
	 * and you want to always trigger a reaction from something like "spine_03".
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings", meta = (EditCondition = "bOverrideAllBoneImpacts"))
	FName BoneReplacement;
	
	/** Map of bones that should be replaced in case these are the ones being hit. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Physical Animation Settings", meta = (EditCondition = "!bOverrideAllBoneImpacts"))
	TMap<FName, FName> BoneReplacements;

	FCombatPhysicalAnimationSettings()
	{
		bOverrideAllBoneImpacts = true;
		MaxBlendWeight = 0.75f;
		DefaultStrength = 1000.f;
		DefaultReactionTime = 2.f;
		FollowUpReactionTime = 1.f;
		KinematicInterpSpeed = 10.f;
		MaxReactionTime = 2.5;
		MinImpactStrengthThreshold = 5.f;
		MaxImpactStrength = 1000.f;
		ActiveReactionStrengthMultiplier = 0.5f;

		ProfileName = TEXT("ImpactReaction");
		BaseBoneName = TEXT("spine_02");
		BoneReplacement = TEXT("spine_02");
	
		static const FName PelvisBoneName = TEXT("pelvis");
		static const FName PelvisReplacementBoneName = TEXT("spine_02");
		BoneReplacements.Add(PelvisBoneName, PelvisReplacementBoneName);
	}
};