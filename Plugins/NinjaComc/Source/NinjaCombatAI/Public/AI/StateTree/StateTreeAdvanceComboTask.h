// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "Runtime/Launch/Resources/Version.h"
#include "Types/ECombatComboEventMode.h"
#include "StateTreeAdvanceComboTask.generated.h"

class AAIController;
class UInputAction;
class UNinjaCombatComboManagerComponent;

USTRUCT()
struct FStateTreeAdvanceComboTaskInstanceData
{
	
	GENERATED_BODY()
	
	/** The AI Controller that is running the State Tree. */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> AIController = nullptr;
	
	/** Determines how the combo is advanced by this Service. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	ECombatComboEventMode EventMode = ECombatComboEventMode::GameplayTag;

	/** Default Input Action used when the Event Mode is set to "Input Action". */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (EditCondition = "EventMode == ECombatComboEventMode::InputAction"))
	TObjectPtr<UInputAction> DefaultInputAction = nullptr;

	/** Default Gameplay Tag used when the Event Mode is set to "Gameplay Tag". */
	UPROPERTY(EditAnywhere, Category = Parameter, meta = (EditCondition = "EventMode == ECombatComboEventMode::GameplayTag"))
	FGameplayTag DefaultGameplayTag = FGameplayTag::EmptyTag;

	/** Informs how many times the combo was advanced by this task. */
	UPROPERTY(EditAnywhere, Category = Output)
	int32 ComboAdvances = 0;
	
	/** Delegate Handle for the Combo Window delegate. */
	FDelegateHandle ComboWindowHandle;
};

/**
 * Advances a Combo using Gameplay Events or Input Actions provided by a customizable logic.
 * This task requires the Combo Manager component provided by the framework, or subclasses of it.
 *
 * The setup expected while using this task is to have the Combo Ability being activated by a task
 * in a parent state (such as the one provided by Ninja GAS), and have a child state running this
 * task. This will allow this task to advance the combo, while the combo ability is running.
 *
 * To handle branching to multiple different combo states, you can have another task evaluating
 * the context and setting proper Gameplay Tags or Input Actions to this one. 
 */
USTRUCT(DisplayName = "Advance Combo", Category = "Combat")
struct NINJACOMBATAI_API FStateTreeAdvanceComboTask : public FStateTreeTaskCommonBase
{
	
	GENERATED_BODY()

	using FInstanceDataType = FStateTreeAdvanceComboTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

protected:

	/**
	 * Determines if this task will require the combo manager and fail if not present.
	 *
	 * You might want to disable this if you are using a State Tree that is shared across
	 * multiple agents, and they may or may not have a Combo Manager/Combo Ability running.
	 */
	UPROPERTY(EditAnywhere, Category = Parameter)
	bool bRequiresComboManager = true;
	
	/**
	 * Advances the combo, for the Combo Manager/Owner provided.
	 * 
	 * It will increment the number of combo advances, in the Instance Data provided, so
	 * other aspects of the state tree can read that in case they need to make decisions.
	 */
	void AdvanceCombo(UNinjaCombatComboManagerComponent* ComboManager, FInstanceDataType* InstanceDataPtr) const;

	/**
	 * Provides the Gameplay Tag used to advance the combo.
	 *
	 * By default, this is the value provided in the Instance Data, but subclasses may
	 * want to create additional logic to support branching to different states.
	 */
	virtual FGameplayTag GetComboGameplayTag(UNinjaCombatComboManagerComponent* ComboManager, const FInstanceDataType* InstanceDataPtr) const;

	/**
	 * Provides the Input Action used to advance the combo.
	 *
	 * By default, this is the value provided in the Instance Data, but subclasses may
	 * want to create additional logic to support branching to different states.
	 */	
	virtual UInputAction* GetComboInputAction(UNinjaCombatComboManagerComponent* ComboManager, const FInstanceDataType* InstanceDataPtr) const;

	/**
	 * Sends a Gameplay Event to advance the combo.
	 *
	 * If the Combo Manager or Event Tag are invalid, then this function will not execute,
	 * and it will return false, which can be used to inform that the combo did not advance.
	 */
	static bool SendGameplayEvent(const UNinjaCombatComboManagerComponent* ComboManager, FGameplayTag EventTag, const UObject* OptionalObject);

#if WITH_EDITOR && (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 5))
public:
	
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
	
#endif
	
};
