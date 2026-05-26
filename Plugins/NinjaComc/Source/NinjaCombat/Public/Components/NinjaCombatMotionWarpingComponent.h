// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "MotionWarpingComponent.h"
#include "Interfaces/Components/CombatMotionWarpingInterface.h"
#include "Types/TargetingSystemTypes.h"
#include "NinjaCombatMotionWarpingComponent.generated.h"

class UGameplayAbility;
class UTargetingPreset;

USTRUCT()
struct FReverseMotionWarpingTrackedActorMap
{
	GENERATED_BODY()
	
	TSet<FName> WarpNames;
	
	void Add(const FName& WarpName) { WarpNames.Add(WarpName); }
	void Remove(const FName& WarpName) { WarpNames.Remove(WarpName); }
	bool IsEmpty() const { return WarpNames.IsEmpty(); }
	bool Contains(const FName& WarpName) const { return WarpNames.Contains(WarpName); }
};

USTRUCT()
struct FCombatWarpTrackingState
{
	GENERATED_BODY()

	UPROPERTY()
	FTransform LastTransform = FTransform::Identity;

	UPROPERTY()
	int32 StableFrames = 0;

	UPROPERTY()
	bool bHasLastTransform = false;

	void Reset()
	{
		LastTransform = FTransform::Identity;
		StableFrames = 0;
		bHasLastTransform = false;
	}
};

/**
 * Specialized version of the Motion Warping Component, integrated with the Combat System.
 */
UCLASS(Blueprintable, ClassGroup = NinjaCombat, meta = (BlueprintSpawnableComponent))
class NINJACOMBAT_API UNinjaCombatMotionWarpingComponent : public UMotionWarpingComponent, public ICombatMotionWarpingInterface
{
	
	GENERATED_BODY()

public:

	UNinjaCombatMotionWarpingComponent(const FObjectInitializer& ObjectInitializer);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	
	// -- Begin Motion Warping implementation
	virtual void SetCombatWarpTarget_Implementation(const FName WarpName, FInstancedStruct WarpContext) override;
	virtual void StopTrackingWarpTarget_Implementation(const FName WarpName) override;
	virtual void ClearCombatWarpTarget_Implementation(const FName WarpName) override;
	// -- End Motion Warping implementation

	/**
	 * Provides the actor being tracked for a given warp name.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Motion Warping")
	virtual AActor* GetTrackedActor(FName WarpName) const;
	
protected:

	/** Map of tracked actors for this motion warping component. */
	UPROPERTY()
	TMap<FName, FInstancedStruct> TrackedActors; 

	/** A reverse map of actors and their tracked names. */
	UPROPERTY()
	TMap<TObjectPtr<AActor>, FReverseMotionWarpingTrackedActorMap> ReverseTrackedActors;

	/** Runtime stability state for tracked warp names. */
	UPROPERTY(Transient)
	TMap<FName, FCombatWarpTrackingState> WarpTrackingStates;
	
	/** Threshold to apply any Motion Warping adjustments. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	float MinimalAdjustmentThreshold;

	/** Threshold to apply any Motion Warping updates. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	float MinimalUpdateThreshold;

	/** Threshold in degrees to consider a rotation update meaningful. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	float MinimalRotationUpdateThreshold;

	/** Number of consecutive stable frames before auto-stopping tracking for a warp name. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	int32 StableFramesToStopTracking;
	
	/**
	 * A vector that is applied to the delta warp location.
	 *
	 * You can use this to do things like "zeroing out" a specific axis, such as the Z axis
	 * to avoid the source character to move vertically, when warping to a bigger target.
	 *
	 * If you need more flexibility, maybe calculating this offset based on each specific
	 * enemy (for example, via an interface), you can also override the function that uses
	 * this value, "ApplyWarpLocationScale".
	 *
	 * Depending on the value of the "ApplyWarpScaleToDelta", this is applied to the final
	 * warp, or just to the delta. 
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	FVector WarpScale;

	/** If set to true, ignores the rotation roll. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	bool bIgnoreRotationRoll;

	/**
	 * If true, allows the avatar to be pushed back to maintain optimal melee distance.
	 * 
	 * The optimal distance is defined by the Animating Ability via the ICombatAbilityDistanceInterface.
	 * When enabled, the warp location will be adjusted to ensure the avatar ends up exactly at that distance,
	 * even if it means moving farther away from the target.
	 *
	 * When false, the warp will only bring the avatar closer if they are too far, but never push them back
	 * if already within range.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	bool bAllowMeleePushback;

	/** Determines if this component is running in debug mode or not. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Motion Warping")
	bool bEnableDebugMode;

	/**
	 * Determines if this component should tick for Motion Warping purposes.
	 */
	virtual bool ShouldTickForMotionWarping() const;

	/**
	 * Checks if there was a meaningful change on the transforms
	 * Considers update thresholds between values.
	 */
	bool HasMeaningfulTransformDelta(const FTransform& NewTransform, const FTransform& ExistingTransform) const;
	
	/**
	 * Checks if the tracked target is still valid.
	 * 
	 * This means the pointer leads to a live object and, if the actor is a combatant,
	 * it is considered to be alive, as per its Damage Manager Component. 
	 */
	virtual bool IsValidTrackedTarget(const AActor* TrackedActor) const;

	/**
	 * Tracks a Combat Warp Target, from a given Targeting Preset.
	 *
	 * @param WarpName				Name of the Warp Target that will be set.
	 * @param WarpContext			The struct containing the Warp Context.
	 */
	virtual void SetCombatWarpTargetFromTargetingPreset(const FName WarpName, FInstancedStruct& WarpContext);
	
	/**
	 * Receives the Target from the targeting request.
	 */
	virtual void HandleTargetReceived(const FTargetingRequestHandle& TargetingHandle, FName WarpName, FInstancedStruct& WarpContext);
	
	/**
	 * Calculates the Warp Location for a target.
	 * 
	 * @param Target		Actor used as a reference for the Warp Location calculation. 
	 * @return				A Vector representing the desired location for the warp.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Motion Warping")
	FVector CalculateWarpLocation(const AActor* Target) const;

	/**
	 * Applies the Melee Optimal Distance from the current Animating Ability.
	 *
	 * This assumes that the current Animation Montage being played is the coming
	 * from a Gameplay Ability, that can be retrieved from the owner's ASC.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Motion Warping")
	void ApplyMeleeOptimalDistance(const AActor* Target, FVector& WarpLocation) const;
	
	/**
	 * Applies a scale to the Warp Location.
	 *
	 * This is useful to cancel an axis, such as the Z-axis to avoid big enemies,
	 * or performing additional scaling to the delta, in case the enemy is too big.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Motion Warping")
	void ApplyWarpLocationScale(const AActor* Target, FVector& WarpLocation) const;
	
	/**
	 * Calculates the Warp Rotation for a target.
	 * 
	 * @param Target		Actor used as a reference for the Warp Rotation calculation. 
	 * @return				A Rotator representing the desired direction for the warp.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Motion Warping")
	FRotator CalculateWarpRotation(const AActor* Target) const;

	/**
	 * Watches the tracked actor, checking for the destroyed/death delegate.
	 */
	virtual void WatchTrackedActor(FName WarpName, AActor* Actor);

	/**
	 * Removes all watch bindings for destroyed/death.
	 */
	virtual void UnwatchTrackedActor(FName WarpName, AActor* Actor);
	
	/**
	 * Handles an actor that has been destroyed.
	 */
	UFUNCTION()
	void HandleActorUnavailable(AActor* Actor);

	void DebugWarpLocationAndRotation(FName WarpName, const AActor* WarpTarget, const FTransform& Transform) const;

	/** Updates or initializes the stability state for a warp name. */
	bool UpdateTrackingStability(const FName WarpName, const FTransform& NewTransform);

	/** Clears runtime tracking state for a warp name. */
	void ClearTrackingState(const FName WarpName);
	
};