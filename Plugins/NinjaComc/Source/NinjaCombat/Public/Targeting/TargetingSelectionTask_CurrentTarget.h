// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Tasks/TargetingSelectionTask_AOE.h"
#include "Tasks/TargetingTask.h"
#include "TargetingSelectionTask_CurrentTarget.generated.h"

/**
 * Selects the current actor set to the Target Manager or performs an AOE if there's none.
 *
 * If there is a current target that can match the pre-requisite criteria, it is the only
 * target selected by this task. If there is no target, or it cannot be used due to the
 * criteria, then the default AOE behavior is executed.
 *
 * On top of the optional criteria (Maximum Distance and Facing Angle), the current target
 * will always be checked for the "Dead State", as per the target's Damage Manager component.
 */
UCLASS()
class NINJACOMBAT_API UTargetingSelectionTask_CurrentTarget : public UTargetingSelectionTask_AOE
{
	
	GENERATED_BODY()

public:
	
	UTargetingSelectionTask_CurrentTarget(const FObjectInitializer& ObjectInitializer);

	// -- Begin Targeting Task overrides.
	virtual void Execute(const FTargetingRequestHandle& TargetingHandle) const override;
	// -- End Targeting Task overrides.

protected:

	/** Fallback to the default AOE behavior if there's no viable combat target. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Target")
	bool bSelectTargetsInArea = true;
	
	/** Determines if a maximum distance criteria will be used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Target", meta = (InlineEditConditionToggle))
	bool bUsesMaximumDistance = true;

	/** Determines if a facing angle criteria will be used. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Target", meta = (InlineEditConditionToggle))
	bool bUsesFacingAngle = true;
	
	/** Maximum distance for the selected target to be usable. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Target", meta = (EditCondition = bUsesMaximumDistance))
	float MaximumDistanceForTargetLock = 150.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Target", meta = (EditCondition = bUsesFacingAngle))
	float FacingAngleThreshold = 90.f;
	
	/** An offset applied to the Actor Location when creating the targeting result. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat Target")
	FVector Offset = FVector::ZeroVector;

	/**
	 * Checks if the provided target is valid. 
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Combat Target Task")
	bool IsValidCombatTarget(const AActor* Source, const AActor* Target) const;
	
	/**
	 * Checks if the target is alive, per the Combat System's design.
	 * It will use the target's Damage Component. If none, then returns false.
	 */
	static bool IsTargetAlive(const AActor* Target);
	
	/**
	 * Checks if the source actor is facing the target actor.
	 * This considers the threshold defined by "Facing Angle".
	 */
	bool CheckFacingAngle(const AActor* Source, const AActor* Target) const;

	/**
	 * Checks if the distance between both actors is supported.
	 * The threshold is defined by "MaximumDistanceForTargetLock".
	 */
	bool CheckDistance(const AActor* Source, const AActor* Target) const;

	/**
	 * Simplifies the task completion call.
	 * Marks the task as completed (default: ETargetingTaskAsyncState::Completed).
	 */
	void CompleteTask(const FTargetingRequestHandle& TargetingHandle, ETargetingTaskAsyncState Result = ETargetingTaskAsyncState::Completed) const;

	/**
	 * Provides the Target Manager from the source.
	 * Supports a combatant and a projectile.
	 */
	static UActorComponent* GetTargetManager(const AActor* Source);
	
#if ENABLE_DRAW_DEBUG
private:

	// -- Begin debug methods
	virtual void DrawDebug(UTargetingSubsystem* TargetingSubsystem, FTargetingDebugInfo& Info, const FTargetingRequestHandle& TargetingHandle, float XOffset, float YOffset, int32 MinTextRowsToAdvance) const override;
	void AddTargetActorDebugString(const FTargetingRequestHandle& TargetingHandle, const AActor* TargetActor) const;
	void ResetSourceActorDebugString(const FTargetingRequestHandle& TargetingHandle) const;
	// -- End debug methods
	
#endif
};

