// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/States/AnimNotifyState_ComboWindow.h"

#include "NinjaCombatFunctionLibrary.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/ActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interfaces/Components/CombatComboManagerInterface.h"

UAnimNotifyState_ComboWindow::UAnimNotifyState_ComboWindow()
{
	bEnableExternalScheduling = true;
}

void UAnimNotifyState_ComboWindow::OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context)
{
	const AActor* Owner = Context.Avatar;
	if (!IsValid(Owner))
	{
		return;
	}
	
	UActorComponent* ComboManager = UNinjaCombatFunctionLibrary::GetComboManagerComponent(Owner);
	if (UNinjaCombatFunctionLibrary::IsValidComboManagerComponent(ComboManager))
	{
		FCombatComboWindowRequest Request;
		Request.Duration = Context.Duration;
		Request.Source = this;
		Request.bEnableFallback = !bIsExternallyScheduled;
		ICombatComboManagerInterface::Execute_OpenComboWindow(ComboManager, Request);
	}	
}

void UAnimNotifyState_ComboWindow::OnScheduledEnd_Implementation(const FCombatAnimationScheduleContext& Context, const bool bWasCancelled)
{
	const AActor* Owner = Context.Avatar;
	if (!IsValid(Owner))
	{
		return;
	}
	
	UActorComponent* ComboManager = UNinjaCombatFunctionLibrary::GetComboManagerComponent(Owner);
	if (UNinjaCombatFunctionLibrary::IsValidComboManagerComponent(ComboManager))
	{
		ICombatComboManagerInterface::Execute_CloseComboWindow(ComboManager);
	}
}

FString UAnimNotifyState_ComboWindow::GetNotifyName_Implementation() const
{
	static FString NotifyName = TEXT("Combo Window");  
	return NotifyName;
}
