// Ninja Bear Studio Inc., all rights reserved.
#include "AI/StateTree/StateTreeCombatantDeadCondition.h"

#include "NinjaCombatFunctionLibrary.h"
#include "StateTreeExecutionContext.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"

#if COMBAT_FOR_UE_5_6_OR_HIGHER
#include "PropertyBindingPath.h"
#endif

#if WITH_EDITOR && COMBAT_HIGHER_THAN_UE_5_4
#include "StateTreeNodeDescriptionHelpers.h"
#endif

bool FStateTreeCombatantDeadCondition::TestCondition(FStateTreeExecutionContext& Context) const
{
	const FInstanceDataType& InstanceData = Context.GetInstanceData(*this);
	const AActor* CombatantActor = InstanceData.CombatantActor;

	if (IsValid(CombatantActor) && CombatantActor->IsA<AController>())
	{
		const AController* Controller = Cast<AController>(CombatantActor);
		CombatantActor = Controller->GetPawn();
	}

	if (!IsValid(CombatantActor))
	{
		return false;
	}

	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(CombatantActor);
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		return false;
	}

	const bool bIsDead = ICombatDamageManagerInterface::Execute_IsDead(DamageManager);
	return bIsDead ^ bInvert;
}

#if WITH_EDITOR && COMBAT_HIGHER_THAN_UE_5_4
FText FStateTreeCombatantDeadCondition::GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView,
	const IStateTreeBindingLookup& BindingLookup, const EStateTreeNodeFormatting Formatting) const
{
	const FInstanceDataType* InstanceData = InstanceDataView.GetPtr<FInstanceDataType>();
	check(InstanceData);

	FText CombatantName;

#if COMBAT_FOR_UE_5_5
	CombatantName = BindingLookup.GetBindingSourceDisplayName(FStateTreePropertyPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, CombatantActor)), Formatting);
#endif
	
#if COMBAT_FOR_UE_5_6_OR_HIGHER
	CombatantName = BindingLookup.GetBindingSourceDisplayName(FPropertyBindingPath(ID, GET_MEMBER_NAME_CHECKED(FInstanceDataType, CombatantActor)), Formatting);
#endif
	
	if (CombatantName.IsEmpty())
	{
		CombatantName = UE::StateTree::DescHelpers::GetText(InstanceData->CombatantActor, Formatting);
	}
	
	const FString CombatantState = bInvert ? TEXT("Alive") : TEXT("Dead");
	
	const FText Format = (Formatting == EStateTreeNodeFormatting::RichText)
		? NSLOCTEXT("CombatantDeadCondition", "ConditionRich", "{CombatantName} <s>is</> {CombatantState}")
		: NSLOCTEXT("CombatantDeadCondition", "Condition", "{CombatantName} is {CombatantState}");	
	
	return FText::FormatNamed(Format,
		TEXT("CombatantName"), CombatantName,
		TEXT("CombatantState"), FText::FromString(CombatantState)
	);
}
#endif

