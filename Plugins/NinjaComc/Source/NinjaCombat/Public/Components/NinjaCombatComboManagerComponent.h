// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatDelegates.h"
#include "NinjaCombatMacros.h"
#include "Components/StateTreeComponent.h"
#include "Interfaces/Components/CombatComboManagerInterface.h"
#include "NinjaCombatComboManagerComponent.generated.h"

class UStateTreeSchema;

/**
 * Manages a Combo, using a State Tree to determine each possible state and transition.
 */
UCLASS(Blueprintable, ClassGroup = NinjaCombat, meta = (BlueprintSpawnableComponent))
class NINJACOMBAT_API UNinjaCombatComboManagerComponent : public UStateTreeComponent, public ICombatComboManagerInterface
{
	
	GENERATED_BODY()

public:

	/** Non-dynamic multicast delegate for the combo window. */
	FComboWindowChanged OnComboWindowChanged;
	
	UNinjaCombatComboManagerComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// -- Begin Actor Component implementation
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Actor Component implementation

	// -- Begin State Tree Component implementation
	#if COMBAT_FOR_UE_5_4_OR_HIGHER
	virtual TSubclassOf<UStateTreeSchema> GetSchema() const override;
	virtual bool CollectExternalData(const FStateTreeExecutionContext& Context, const UStateTree* StateTree, TArrayView<const FStateTreeExternalDataDesc> Data, TArrayView<FStateTreeDataView> OutDataViews) const override;
	virtual bool SetContextRequirements(FStateTreeExecutionContext& Context, bool bLogErrors = false) override;
	#endif

	#if COMBAT_FOR_UE_5_6_OR_HIGHER
	virtual void ValidateStateTreeReference() override;
	#endif	
	// -- End State Tree Component implementation
	
	// -- Begin Combo Manager implementation
	virtual void BindToComboWindowChangedDelegate_Implementation(const FComboWindowChangedDelegate& Delegate) override;
	virtual void BindToTargetCountChangedDelegate_Implementation(const FComboTargetCountChangedDelegate& Delegate) override;
	virtual void BindToComboCountChangedDelegate_Implementation(const FComboCountChangedDelegate& Delegate) override;
	virtual void BindToComboFinishedDelegate_Implementation(const FComboFinishedDelegate& Delegate) override;
	virtual void UnbindFromComboWindowChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromComboTargetCountDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromComboCountChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromComboFinishedDelegate_Implementation(const UObject* Source) override;
	virtual void OpenComboWindow_Implementation(const FCombatComboWindowRequest& Request) override;
	virtual void CloseComboWindow_Implementation() override;
	virtual void SetComboCount_Implementation(int32 NewComboCount) override;
	virtual void StartCombo_Implementation(UStateTree* NewComboTree) override;
	virtual void AdvanceCombo_Implementation(FGameplayTag ComboEventTag) override;
	virtual void RegisterTargetFromCurrentAttack_Implementation(const AActor* Target) override;
	virtual void ResetTargetCount_Implementation() override;
	virtual void ResetCombo_Implementation(bool bWasInterrupted) override;
	virtual bool HasChangedStateDuringThisWindow_Implementation() const override { return bChangedStateDuringThisWindow; }
	virtual bool InComboWindow_Implementation() const override { return bInComboWindow; }
	virtual int32 GetComboCount_Implementation() const override { return ComboCount; }
	virtual int32 GetTargetCount_Implementation() const override { return TargetCount; }
	// -- End Combo Manager implementation
	
protected:

	/** Notifies that the running combo is in the combo window. */
	UPROPERTY(BlueprintAssignable, Category = "Combo Manager")
	FComboWindowChangedMCDelegate DynamicComboWindowChanged;

	/** Notifies the count of targets that were hit by the current attack. */
	UPROPERTY(BlueprintAssignable, Category = "Combo Manager")	
	FComboTargetCountMCDelegate OnTargetCountChanged;
	
	/** Notifies that the combo count has been changed. */
	UPROPERTY(BlueprintAssignable, Category = "Combo Manager")
	FComboCountChangedMCDelegate OnComboCountChanged;
	
	/** Notifies that the running combo has ended. */
	UPROPERTY(BlueprintAssignable, Category = "Combo Manager")
	FComboFinishedMCDelegate OnComboFinished;

	/** Stores the combo window state. */
	UPROPERTY(ReplicatedUsing = OnRep_InComboWindow)
	uint8 bInComboWindow:1;

	/** Amount of targets hit by the current attack. */
	UPROPERTY(ReplicatedUsing = OnRep_TargetCount)
	int32 TargetCount;
	
	/** Counts how many iterations in the current combo. */
	UPROPERTY(ReplicatedUsing = OnRep_ComboCount)
	int32 ComboCount;

	/**
	 * If set to true, will broadcast each target received. Otherwise, only the first one.
	 *
	 * If you only need to know if the current ability hit a target, so the combo can continue,
	 * then setting this to false will save replicating of combo values, past one.
	 *
	 * If you need to know the exact count of actors hit, then set this to true, but then the
	 * value will replicate on each target hit.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo Manager")
	bool bUpdateOnEveryTarget;

	/**
	 * A minimum amount of time required between each advance command.
	 *
	 * This is useful to avoid spamming inputs that might end up in the same window, especially
	 * during replication/prediction when it's actually possible to have some lag and two inputs
	 * going through before the window closes.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo Manager")
	float RequiredIntervalToAdvance;
	
	/**
	 * Checks if the owner is authoritative.
	 */
	bool HasAuthority() const;

	/**
	 * Checks if the owner is locally controlled.
	 */
	bool IsLocallyControlled() const;
	
	/**
	 * Checks if the owner is authoritative or locally controlled.
	 */
	bool HasAuthorityOrIsLocallyControlled() const;

	/** Timer-friendly function that invokes the interface and closes the Combo Window. */
	UFUNCTION()
	void CloseComboWindowFromFallback();
	
	/**
	 * Reacts to the replication of the "Combo Window" property.
	 */
	UFUNCTION()
	virtual void OnRep_InComboWindow(bool bWasInComboWindow);

	/**
	 * Reacts to the replication of the "Target Count" property.
	 */
	UFUNCTION()
	virtual void OnRep_TargetCount(int32 PreviousTargetCount);
	
	/**
	 * Reacts to the replication of the "Combo Count" property.
	 */
	UFUNCTION()
	virtual void OnRep_ComboCount(int32 PreviousComboCount);
	
private:

	/** Blocks multiple changes, from spamming, in the same state. */
	bool bChangedStateDuringThisWindow;

	/** Last time the combo was advanced. */
	float LastAdvanceTime;

	/** Timer Handle for the combo window. */
	FTimerHandle ComboWindowTimerHandle;
	
	/** Delegate Handle for the Combo Window Tag event listener. */
	FDelegateHandle ComboWindowTagHandle;

	/** Source for the active combo window. */
	TWeakObjectPtr<const UObject> ActiveWindowSource;

	/** Active request id for the current combo window. */
	int32 ActiveWindowRequestId;
	
	/** Adds or removes the Combo Window state tag. */
	void SynchronizeLooseComboWindowTag() const;
	
	/** Helps determine if a status is final. */
	static bool IsFinished(const EStateTreeRunStatus& StateTreeRunStatus);

	/** Checks if the combo can advance with the current state. */
	bool CanAdvanceCombo(const FGameplayTag& ComboEventTag) const;

	/** Notifies a change in the tree status, so we can cancel/end the combo ability. */
	UFUNCTION()
	void HandleTreeStatusChanged(EStateTreeRunStatus StateTreeRunStatus);
	
};