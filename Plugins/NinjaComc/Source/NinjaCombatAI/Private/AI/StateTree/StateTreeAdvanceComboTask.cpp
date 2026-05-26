// Ninja Bear Studio Inc., all rights reserved.
#include "AI/StateTree/StateTreeAdvanceComboTask.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AIController.h"
#include "InputAction.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"
#include "StateTreeExecutionContext.h"
#include "Components/NinjaCombatComboManagerComponent.h"
#include "GameFramework/Pawn.h"
#include "VisualLogger/VisualLogger.h"

EStateTreeRunStatus FStateTreeAdvanceComboTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.AIController)
	{
		UE_VLOG(Context.GetOwner(), LogStateTree, Error, TEXT("FStateTreeAdvanceComboTask failed since AIController is missing."));
		return EStateTreeRunStatus::Failed;
	}

	const APawn* Pawn = InstanceData.AIController->GetPawn();
	UNinjaCombatComboManagerComponent* ComboManager = Cast<UNinjaCombatComboManagerComponent>(UNinjaCombatFunctionLibrary::GetComboManagerComponent(Pawn));
	if (!IsValid(ComboManager))
	{
		if (bRequiresComboManager)
		{
			UE_VLOG(Context.GetOwner(), LogStateTree, Error, TEXT("FStateTreeAdvanceComboTask failed since Pawn does not have the Combat Combo Manager."));
			return EStateTreeRunStatus::Failed;
		}
		
		UE_VLOG(Context.GetOwner(), LogStateTree, Log, TEXT("FStateTreeAdvanceComboTask will run but no execution will happen since the Pawn does not have the Combat Combo Manager."));
		return EStateTreeRunStatus::Running;	
	}

	InstanceData.ComboWindowHandle = ComboManager->OnComboWindowChanged.AddLambda([ComboManager, this, InstanceDataRef = Context.GetInstanceDataStructRef(*this)](const UActorComponent* Broadcaster, const bool bInComboWindow) mutable
	{
		#if (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 3))
		FInstanceDataType* InstanceDataPtr = InstanceDataRef.GetPtr();
		if (InstanceDataPtr && Broadcaster == ComboManager && bInComboWindow)
		{
			AdvanceCombo(ComboManager, InstanceDataPtr);
		}
		#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION == 3
		FInstanceDataType& InstanceDataPtr = *InstanceDataRef;
		if (Broadcaster == ComboManager && bInComboWindow)
		{
			// In 5.3 this dereferencing might actually crash since the ref may be invalidated while in use.
			// This is the reason why the dereference operator was even marked as deprecated in 5.4.
			AdvanceCombo(ComboManager, &InstanceDataPtr);
		}
		#endif
	});

	return EStateTreeRunStatus::Running;
}

void FStateTreeAdvanceComboTask::AdvanceCombo(UNinjaCombatComboManagerComponent* ComboManager, FInstanceDataType* InstanceDataPtr) const
{
	bool bGameplayEventSent = false;
	
	const ECombatComboEventMode EventMode = InstanceDataPtr->EventMode;
	switch (EventMode)
	{
		// We are forwarding Gameplay Tags as events. So all we need is a valid Gameplay Tag
		// that can be used as an Event by the Ability System Component. The optional object
		// (in this case, an Input Action) is irrelevant. An empty tag aborts the event.
		//		
		case ECombatComboEventMode::GameplayTag:
		{
			const FGameplayTag EventTag = GetComboGameplayTag(ComboManager, InstanceDataPtr);
			bGameplayEventSent = SendGameplayEvent(ComboManager, EventTag, nullptr);
			break;
		}
		// We are using the default Combo Event Tag, sending the Input Action as the optional
		// object, which will be used by the Combo Ability to determine the correct Event Tag.
		// However, if we don't have a valid Input Action, then we'll abort the event (empty tag).
		//
		case ECombatComboEventMode::InputAction:
		{
			const UInputAction* InputAction = GetComboInputAction(ComboManager, InstanceDataPtr);
			const FGameplayTag EventTag = IsValid(InputAction) ? Tag_Combat_Event_Combo_Attack : FGameplayTag::EmptyTag;
			bGameplayEventSent = SendGameplayEvent(ComboManager, EventTag, InputAction);
			break;
		}		
	}

	if (bGameplayEventSent)
	{
		InstanceDataPtr->ComboAdvances++;	
	}
}

FGameplayTag FStateTreeAdvanceComboTask::GetComboGameplayTag(UNinjaCombatComboManagerComponent* ComboManager, const FInstanceDataType* InstanceDataPtr) const
{
	return InstanceDataPtr->DefaultGameplayTag;
}

UInputAction* FStateTreeAdvanceComboTask::GetComboInputAction(UNinjaCombatComboManagerComponent* ComboManager, const FInstanceDataType* InstanceDataPtr) const
{
	return InstanceDataPtr->DefaultInputAction;
}

bool FStateTreeAdvanceComboTask::SendGameplayEvent(const UNinjaCombatComboManagerComponent* ComboManager, FGameplayTag const EventTag, const UObject* OptionalObject)
{
	if (!IsValid(ComboManager) || !EventTag.IsValid())
	{
		return false;
	}

	const AActor* AbilityOwner = ComboManager->GetOwner();
	UAbilitySystemComponent* AbilityComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(AbilityOwner);
	if (!IsValid(AbilityComponent))
	{
		return false;
	}
	
	FGameplayEventData Payload;
	Payload.EventTag = EventTag;
	Payload.Instigator = AbilityOwner;
	Payload.Target = AbilityOwner;
	Payload.OptionalObject = OptionalObject;
	AbilityComponent->HandleGameplayEvent(EventTag, &Payload);

	return true;
}

void FStateTreeAdvanceComboTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);

	if (!IsValid(InstanceData.AIController))
	{
		UE_VLOG(Context.GetOwner(), LogStateTree, Warning, TEXT("FStateTreeAdvanceComboTask AIController is invalid in ExitState."));
		return;
	}

	const APawn* Pawn = InstanceData.AIController->GetPawn();
	UNinjaCombatComboManagerComponent* ComboManager = Cast<UNinjaCombatComboManagerComponent>(UNinjaCombatFunctionLibrary::GetComboManagerComponent(Pawn));
	if (IsValid(ComboManager))
	{
		ComboManager->OnComboWindowChanged.Remove(InstanceData.ComboWindowHandle);
		InstanceData.ComboWindowHandle.Reset();
	}
}

#if WITH_EDITOR && (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 5))
FText FStateTreeAdvanceComboTask::GetDescription(const FGuid& ID, const FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, const EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);

	FText Value = FText::GetEmpty();

	if (InstanceData->EventMode == ECombatComboEventMode::GameplayTag)
	{
		if (InstanceData->DefaultGameplayTag.IsValid())
		{
			Value = FText::Format(NSLOCTEXT("StateTree", "ComboTag", "{0}"),
				FText::FromString(InstanceData->DefaultGameplayTag.ToString()));
		}
		else
		{
			Value = NSLOCTEXT("StateTree", "EmptyTag", "Empty Tag");
		}
	}
	else if (InstanceData->EventMode == ECombatComboEventMode::InputAction)
	{
		if (InstanceData->DefaultGameplayTag.IsValid())
		{
			Value = FText::Format(NSLOCTEXT("StateTree", "ComboInput", "{0}"),
				FText::FromString(GetNameSafe(InstanceData->DefaultInputAction)));
		}
		else
		{
			Value = NSLOCTEXT("StateTree", "EmptyInput", "Empty Input");
		}
	}

	const FText Format = (Formatting == EStateTreeNodeFormatting::RichText)
		? NSLOCTEXT("StateTree", "AbilityRich", "<b>Advance Combo</> {ComboData}")
		: NSLOCTEXT("StateTree", "Ability", "Advance Combo {ComboData}");

	return FText::FormatNamed(Format,
		TEXT("ComboData"), Value);
}
#endif
