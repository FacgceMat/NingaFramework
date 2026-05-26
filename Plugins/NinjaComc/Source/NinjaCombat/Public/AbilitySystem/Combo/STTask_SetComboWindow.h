// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "STTask_SetComboWindow.generated.h"

class UActorComponent;

UENUM(BlueprintType)
enum class EComboWindowState : uint8
{
	Open, 
	Closed
};

USTRUCT()
struct NINJACOMBAT_API FComboTreeSetComboWindowTaskInstanceData
{
	GENERATED_BODY()

	/** Combo Manager component, usually provided by the context. */
	UPROPERTY(EditAnywhere, Category = Context, meta = (MustImplement = "/Script/NinjaCombat.CombatComboManagerInterface"))
	TObjectPtr<UActorComponent> ComboManager;

	/** New state for the combo window. */
	UPROPERTY(EditAnywhere, Category = Parameter)
	EComboWindowState NewComboWindowState = EComboWindowState::Open;
};

/**
 * Deliberately sets the combo window state.
 * 
 * This is useful when you want to listen for combo events, usually from a branch node,
 * without relying on animations to open or close the combo window.
 * 
 * For example, you can keep the combo window open while waiting for input and then
 * route the combo from any valid action, such as primary or secondary attacks.
 * 
 * This task does not consider the current combo count. If that matters for your flow,
 * add a condition before this task, for example checking if the combo count is zero.
 */
USTRUCT(DisplayName = "Set Combo Window", Category = "Combat")
struct NINJACOMBAT_API FComboTreeSetComboWindowTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	using FInstanceDataType = FComboTreeSetComboWindowTaskInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;
};
