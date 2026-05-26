// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Combo/STTask_SetComboWindow.h"

#include "NinjaCombatFunctionLibrary.h"
#include "StateTreeExecutionContext.h"
#include "Components/ActorComponent.h"
#include "Interfaces/Components/CombatComboManagerInterface.h"

EStateTreeRunStatus FComboTreeSetComboWindowTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	
	UActorComponent* ComboManager = InstanceData.ComboManager;
	if (!UNinjaCombatFunctionLibrary::IsValidComboManagerComponent(ComboManager))
	{
		return EStateTreeRunStatus::Failed;
	}
	
	const EComboWindowState NewComboWindowState = InstanceData.NewComboWindowState;
	switch (NewComboWindowState)
	{
		case EComboWindowState::Open:
		{
			const FCombatComboWindowRequest Request = FCombatComboWindowRequest(ComboManager);
			ICombatComboManagerInterface::Execute_OpenComboWindow(ComboManager, Request);
			break;
		}
		case EComboWindowState::Closed:
			ICombatComboManagerInterface::Execute_CloseComboWindow(ComboManager);
			break;
		
		default:
			// We don't know what we are supposed to do here!
			return EStateTreeRunStatus::Failed;
	}
	
	return EStateTreeRunStatus::Succeeded;
}
