// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Combo/StateTreeActivateComboAbilityTask.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AIController.h"
#include "NinjaCombatFunctionLibrary.h"
#include "StateTreeExecutionContext.h"
#include "Abilities/GameplayAbility.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/Components/CombatComboManagerInterface.h"
#include "VisualLogger/VisualLogger.h"

bool FStateTreeActivateComboAbilityTaskInstanceData::CheckAbilityThatHasEnded(const FAbilityEndedData& AbilityEndedData) const
{
	FGameplayTagContainer AbilityThatEndedTags = FGameplayTagContainer();
	if (!IsValid(AbilityEndedData.AbilityThatEnded) || !AbilityEndedData.AbilitySpecHandle.IsValid())
	{
		return false;
	}
	
#if COMBAT_FOR_UE_5_5_OR_HIGHER
	AbilityThatEndedTags.AppendTags(AbilityEndedData.AbilityThatEnded->GetAssetTags());
#else
	AbilityThatEndedTags.AppendTags(AbilityEndedData.AbilityThatEnded->AbilityTags);
#endif

	// Check that the ability that ended has all activation tags that we are targeting.
	return AbilityThatEndedTags.HasAll(AbilityTags);
}

void FStateTreeActivateComboAbilityTaskInstanceData::ResetBindings()
{
	if (AbilityComponent.IsValid() && AbilityEndedDelegateHandle.IsValid())
	{
		// Remove the binding from the ASC, before removing the pointers.
		AbilityComponent->OnAbilityEnded.Remove(AbilityEndedDelegateHandle);
	}
	
	AbilityComponent.Reset();
	AbilityEndedDelegateHandle.Reset();
}

EStateTreeRunStatus FStateTreeActivateComboAbilityTask::EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponent(Context);
	if (!AbilityComponent)
	{
		UE_VLOG(Context.GetOwner(), LogStateTree, Error, TEXT("FStateTreeActivateComboAbilityTask::EnterState failed since Pawn does not have an ASC."));
		return EStateTreeRunStatus::Failed;
	}

	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	InstanceData.bAbilityHasEnded = false;
	InstanceData.AbilitySpecHandle = FGameplayAbilitySpecHandle();
	InstanceData.AbilityComponent = AbilityComponent;

	return ActivateAbility(Context);
}

EStateTreeRunStatus FStateTreeActivateComboAbilityTask::Tick(FStateTreeExecutionContext& Context, const float DeltaTime) const
{
	EStateTreeRunStatus Status = EStateTreeRunStatus::Running;

	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.bAbilityHasEnded)
	{
		UE_VLOG(Context.GetOwner(), LogStateTree, Log,
			TEXT("FStateTreeActivateComboAbilityTask has received ability status: %s: %s."),
			*InstanceData.AbilityTags.ToStringSimple(),
			InstanceData.bAbilityWasCancelled ? TEXT("been cancelled") : TEXT("ended"));

		Status = InstanceData.bAbilityWasCancelled ?
			EStateTreeRunStatus::Failed : EStateTreeRunStatus::Succeeded;
	}
	
	return Status;
}

void FStateTreeActivateComboAbilityTask::ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (InstanceData.AbilityComponent.IsValid() && InstanceData.AbilityComponent->IsValidLowLevelFast())
	{
		UAbilitySystemComponent* AbilityComponent = InstanceData.AbilityComponent.Get();

		// Delegate cleanup (only if actually bound).
		if (InstanceData.AbilityEndedDelegateHandle.IsValid())
		{
			AbilityComponent->OnAbilityEnded.Remove(InstanceData.AbilityEndedDelegateHandle);
			InstanceData.AbilityEndedDelegateHandle.Reset();
		}

		// Cancel ability if it's still running.
		if (!InstanceData.bAbilityHasEnded && InstanceData.bCancelAbilityWhenStateEnds)
		{
			UE_VLOG(Context.GetOwner(), LogStateTree, Log,
				TEXT("FStateTreeActivateComboAbilityTask forcing cancellation of ability activated by %s."),
				*InstanceData.AbilityTags.ToStringSimple());

			if (InstanceData.AbilitySpecHandle.IsValid())
			{
				AbilityComponent->CancelAbilityHandle(InstanceData.AbilitySpecHandle);
			}
			else
			{
				AbilityComponent->CancelAbilities(&InstanceData.AbilityTags);
			}
		}		
	}
	
	InstanceData.AbilityEndedDelegateHandle.Reset();
	InstanceData.AbilityComponent.Reset();
}

UAbilitySystemComponent* FStateTreeActivateComboAbilityTask::GetAbilitySystemComponent(const FStateTreeExecutionContext& Context)
{
	const AActor* OwnerActor = Cast<AActor>(Context.GetOwner());
	if (!IsValid(OwnerActor))
	{
		return nullptr;
	}

	if (OwnerActor->IsA<AAIController>())
	{
		const APawn* OwnerPawn = Cast<AAIController>(OwnerActor)->GetPawn();
		return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerPawn);
	}

	// Simply try to obtain the ASC directly from the actor (probably a pawn/character).
	return UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(OwnerActor);	
}

EStateTreeRunStatus FStateTreeActivateComboAbilityTask::ActivateAbility(const FStateTreeExecutionContext& Context) const
{
	FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (!InstanceData.AbilityComponent.IsValid())
	{
		UE_VLOG(Context.GetOwner(), LogStateTree, Error, TEXT("FStateTreeActivateComboAbilityTask::ActivateAbility failed, context has an invalid ASC."));
		return EStateTreeRunStatus::Failed;
	}

	UAbilitySystemComponent* AbilityComponent = InstanceData.AbilityComponent.Get();
	const FDelegateHandle Handle = AbilityComponent->OnAbilityEnded.AddLambda([InstanceDataRef = Context.GetInstanceDataStructRef(*this)](const FAbilityEndedData& AbilityEndedData) mutable
	{
		if (InstanceDataRef.IsValid())
		{
			FInstanceDataType* InstanceDataPtr = InstanceDataRef.GetPtr();
			if (InstanceDataPtr && InstanceDataPtr->CheckAbilityThatHasEnded(AbilityEndedData))
			{
				InstanceDataPtr->bAbilityHasEnded = true;
				InstanceDataPtr->AbilitySpecHandle = AbilityEndedData.AbilitySpecHandle;
				InstanceDataPtr->bAbilityWasCancelled = AbilityEndedData.bWasCancelled;
				InstanceDataPtr->ResetBindings();
			}
		}
	});

	bool bActivated = false; 
	if (Handle.IsValid())
	{
		InstanceData.AbilityEndedDelegateHandle = Handle;

		const FGameplayTagContainer AbilityTriggerTags = Context.GetInstanceData(*this).AbilityTags;
		UE_VLOG(Context.GetOwner(), LogStateTree, Log, TEXT("FStateTreeActivateGameplayAbilityTask will activate ability using %s."), *AbilityTriggerTags.ToStringSimple());
		
		bActivated = AbilityComponent->TryActivateAbilitiesByTag(AbilityTriggerTags);
		if (bActivated)
		{
			UpdateComboCount(Context);
		}
	}
	
	return bActivated ? EStateTreeRunStatus::Running : EStateTreeRunStatus::Failed;	
}

void FStateTreeActivateComboAbilityTask::UpdateComboCount(const FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	if (UNinjaCombatFunctionLibrary::IsValidComboManagerComponent(InstanceData.ComboManager))
	{
		switch (InstanceData.ChangeOnActivation)
		{
			case EComboCountChange::IncrementCount:
				{
					const int32 ComboCount = ICombatComboManagerInterface::Execute_GetComboCount(InstanceData.ComboManager);
					ICombatComboManagerInterface::Execute_SetComboCount(InstanceData.ComboManager, ComboCount + 1);
					break;
				}
			case EComboCountChange::ResetCount:
				{
					ICombatComboManagerInterface::Execute_SetComboCount(InstanceData.ComboManager, 0);
					break;
				}
			default: break;
		}
	}
}

#if WITH_EDITOR && COMBAT_HIGHER_THAN_UE_5_4
FText FStateTreeActivateComboAbilityTask::GetDescription(const FGuid& ID, const FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup, const EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);

	FText TagsText= FText::GetEmpty();
	if (InstanceData->AbilityTags.IsValid())
	{
		TagsText = FText::Format(NSLOCTEXT("ComboAbilityTask", "AbilityTags", "{0}"),
			FText::FromString(InstanceData->AbilityTags.ToStringSimple()));
	}
	else
	{
		TagsText = NSLOCTEXT("ComboAbilityTask", "EmptyTags", "Empty Tags");
	}

	FText CountText = FText::GetEmpty();
	switch (InstanceData->ChangeOnActivation)
	{
	case EComboCountChange::NoChange:
		CountText = NSLOCTEXT("ComboAbilityTask", "NoChangeCount", "No Change");
		break;
	case EComboCountChange::IncrementCount:
		CountText = NSLOCTEXT("ComboAbilityTask", "IncrementCount", "Increment Count");
		break;
	case EComboCountChange::ResetCount:
		CountText = NSLOCTEXT("ComboAbilityTask", "ResetCount", "Reset Count");
		break;
	default:
		CountText = NSLOCTEXT("ComboAbilityTask", "UndefinedCount", "Undefined");
		break;
	}
	
	const FText Format = (Formatting == EStateTreeNodeFormatting::RichText)
		? NSLOCTEXT("ComboAbilityTask", "AbilityRich", "Activate Combo Ability <b>{AbilityTags}</> and <b>{CountUpdate}</>")
		: NSLOCTEXT("ComboAbilityTask", "Ability", "Activate Ability {AbilityTags} and {CountUpdate}");

	return FText::FormatNamed(Format,
		TEXT("AbilityTags"), TagsText,
		TEXT("CountUpdate"), CountText);
}
#endif
