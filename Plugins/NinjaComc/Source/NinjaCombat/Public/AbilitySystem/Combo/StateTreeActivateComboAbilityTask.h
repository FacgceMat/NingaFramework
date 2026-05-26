// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystemComponent.h"
#include "EComboCountChange.h"
#include "NinjaCombatMacros.h"
#include "StateTreeTaskBase.h"
#include "StateTreeActivateComboAbilityTask.generated.h"

USTRUCT()
struct FStateTreeActivateComboAbilityTaskInstanceData
{
	
	GENERATED_BODY()

	/** Reference to the combo manager available in the context. */
	UPROPERTY(EditAnywhere, Category = Context, meta = (MustImplement = "/Script/NinjaCombat.CombatComboManagerInterface"))
	TObjectPtr<UActorComponent> ComboManager = nullptr;
	
	/** Gameplay Tags used to activate the ability. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	FGameplayTagContainer AbilityTags = FGameplayTagContainer::EmptyContainer;

	/** How to modify the Combo Count if there's an activation. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	EComboCountChange ChangeOnActivation = EComboCountChange::IncrementCount;

	/** If true, deliberately cancels the ability if the state ends. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bCancelAbilityWhenStateEnds = false;
	
	/** Owner Ability System Component. */
	TWeakObjectPtr<UAbilitySystemComponent> AbilityComponent = nullptr;
	
	/** Informs when the ability has ended. */
	UPROPERTY(EditAnywhere, Category = Output)
	bool bAbilityHasEnded = false;
	
	/** Informs if this ability was canceled. */
	UPROPERTY(EditAnywhere, Category = Output)
	bool bAbilityWasCancelled = false;

	/** Spec for the Gameplay Ability that has Ended. */
	FGameplayAbilitySpecHandle AbilitySpecHandle = FGameplayAbilitySpecHandle();

	/** Delegate Handle provided by the ASC. */
	FDelegateHandle AbilityEndedDelegateHandle;

	/**
	 * Checks that a given "Ability Ended" data contains the ability tracked by this struct.
	 * The comparison happens using the Activation Tags configured in the task data.
	 */
	bool CheckAbilityThatHasEnded(const FAbilityEndedData& AbilityEndedData) const;

	/**
	 * Reset the bindings, keeping the outcome data (ability ended, cancellation, spec, etc.). 
	 * This will clear the handle and ability system component, which are not needed anymore
	 */
	void ResetBindings();
	
};

/**
 * Activates a Gameplay Ability and completes the state when the ability finishes.
 *
 * This task also integrates with a Combo Manager to update the combo count, as defined by
 * its configuration resetting, updating or ignoring it as needed.
 */
USTRUCT(meta = (DisplayName = "Activate Combo Ability", Category = "Combat"))
struct NINJACOMBAT_API FStateTreeActivateComboAbilityTask : public FStateTreeTaskCommonBase
{
	
	GENERATED_BODY()

	using FInstanceDataType = FStateTreeActivateComboAbilityTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual EStateTreeRunStatus Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:

	/**
	 * Retrieves the Ability System component from the context owner.
	 * It will attempt to find the ASC for an owner that is an AI Controller or Pawn.
	 */
	static UAbilitySystemComponent* GetAbilitySystemComponent(const FStateTreeExecutionContext& Context);
	
	/**
	 * Activates the ability requested in the context.
	 *
	 * @param Context				Context providing activation info.
	 * @return						True if the activation is successful.
	 */
	virtual EStateTreeRunStatus ActivateAbility(const FStateTreeExecutionContext& Context) const;

	/**
	 * Obtains the Combo Component from the Owner and modifies the Combo Count as necessary.
	 */
	void UpdateComboCount(const FStateTreeExecutionContext& Context) const;
	
#if WITH_EDITOR && COMBAT_HIGHER_THAN_UE_5_4
public:
	
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
	
#endif
};
