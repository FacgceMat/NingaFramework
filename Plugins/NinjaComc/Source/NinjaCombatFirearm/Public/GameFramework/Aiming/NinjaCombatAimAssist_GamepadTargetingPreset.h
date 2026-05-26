// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/NinjaCombatAimAssist.h"
#include "NinjaCombatAimAssist_GamepadTargetingPreset.generated.h"

class UTargetingPreset;

/**
 * Based on a gamepad intent, applies a targeting preset to find the best target.
 * 
 * This is useful on top-down perspectives, where there's not a lot of precision while 
 * aiming with the gamepad, just a general direction (twin-stick control scheme).
 * 
 * This Aim Assist can capture viable enemies, for example, in a cone ahead of the player,
 * considering its last Aim Intent, and determine what's the best/most aligned target.
 */
UCLASS(meta = (DisplayName = "Gamepad Targeting Preset"))
class NINJACOMBATFIREARM_API UNinjaCombatAimAssist_GamepadTargetingPreset : public UNinjaCombatAimAssist
{
	
	GENERATED_BODY()
	
public:
	
	virtual void PostInitProperties() override;
	
	virtual bool ResolveAimAssist_Implementation(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, const FCombatFirearmAimIntent& AimIntent,
		const FVector& AimOrigin, const FVector& RawAimDirection, FVector& ModifiedAimDirection) const override;
	
#if WITH_EDITOR
	
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	
#endif
	
protected:

	/** 
	 * Targeting Preset used to discover potential aim assist targets.
	 * 
	 * This preset defines how candidate targets are gathered, filtered, and prioritized
	 * before any aim bias is applied. 
	 * 
	 * The aim assist will only consider targets produced by this preset and will not 
	 * perform any additional spatial queries on its own.
	 */	
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist")
	TObjectPtr<UTargetingPreset> TargetingPreset;

	/** 
	 * Strength of the aim assist bias applied toward the selected target.
	 * 
	 * This value represents a linear interpolation between the raw aim direction
	 * provided by the player and the direction toward the selected assist target:
	 * 
	 * Lower values result in a softer assist; higher values lead to a stronger snap.
	 * 
	 * <pre>
	 * 0.0 = no aim assist applied
	 * 1.0 = fully use the target direction
	 * </pre>
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AssistStrength = 0.25f;

	/** 
	 * Maximum angular deviation (in degrees) allowed between the raw aim direction and a target.
	 * Smaller values result in a tighter aim cone, larger values allow more generous assist.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist", meta = (ClampMin = "0.0", ClampMax = "180.0", Units = "Degrees"))
	float AimConeHalfAngleDegrees = 32.0f;
	
	/** Cached cosine of AimConeHalfAngleDegrees for fast dot product checks. */
	float CachedDotThreshold = 0.f;
	
	/** 
	 * Maximum distance at which aim assist can influence aim.
	 * Targets beyond this distance will be ignored.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist", meta = (ClampMin = "1.0"))
	float MaxAssistDistance = 1200.0f;

	/** 
	 * Minimum distance at which aim assist reaches full strength.
	 * Targets closer than this distance receive maximum weighting.
	 */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist", meta = (ClampMin = "0.0"))
	float FullStrengthDistance = 300.0f;
	
	/** Maximum time (seconds) the previous target remains eligible for stickiness. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist", meta = (ClampMin = "0.0", Units = Seconds))
	float StickinessTimeout = 0.25f;

	/** Extra dot margin required to switch away from a sticky target. */
	UPROPERTY(EditDefaultsOnly, Category = "Aim Assist", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float TargetSwitchDotBonus = 0.05f;	
	
	/** Transient cache used to reduce aim jitter between frames. */
	mutable TWeakObjectPtr<AActor> LastAssistedTarget;

	/** World time when the last assist was applied. */
	mutable float LastAssistTime = -FLT_MAX;	
	
	/**
	 * Processes targeting results and optionally applies aim assist.
	 *
	 * @param Avatar				The actor performing the aim.
	 * @param Firearm				The firearm requesting aim assist.
	 * @param AimOrigin				World-space origin of the shot.
	 * @param RawAimDirection		Raw already-normalized aim direction.
	 * @param TargetHits			Targeting system hit results.
	 * @param OutModifiedDirection	Resulting assisted direction.
	 * @return						True if aim assist was applied.
	 */
	virtual bool ProcessTargetingResults(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm,
		const FVector& AimOrigin, const FVector& RawAimDirection, const TArray<FHitResult>& TargetHits,
		FVector& OutModifiedDirection) const;
	
	/** 
	 * Computes the assist weight, based on the distance and threshold.
	 */
	float ComputeDistanceWeight(float Distance) const;

	/** 
	 * Tries to use a previously selected sticky target, before moving to another one.
	 */
	bool TryUseStickyTarget(const FVector& AimOrigin, const FVector& RawAimDirection, const float CurrentTime, FVector& OutDirection) const;	
	
	/** Helper to recompute the cached dot filter. */
	void RecomputeAimConeThreshold();
	
};
