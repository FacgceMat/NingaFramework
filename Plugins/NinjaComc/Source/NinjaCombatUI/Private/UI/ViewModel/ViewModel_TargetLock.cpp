// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/ViewModel_TargetLock.h"

#include "NinjaCombatDelegates.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/Components/CombatTargetManagerInterface.h"

void UViewModel_TargetLock::SetWidgetOwner_Implementation(APlayerController* NewWidgetOwner)
{
	ClearWidgetOwner_Implementation();

	if (!IsValid(NewWidgetOwner))
	{
		UpdateTargetLockStateAndBroadcast(nullptr);
		return;
	}

	OwningPlayerControllerPtr = NewWidgetOwner;

	const APawn* PlayerPawn = NewWidgetOwner->GetPawn();
	if (!IsValid(PlayerPawn))
	{
		COMBAT_LOG_ARGS(Warning, "No Combatant retrieved from Controller %s!", *GetNameSafe(NewWidgetOwner));
		UpdateTargetLockStateAndBroadcast(nullptr);
		return;
	}

	UActorComponent* TargetComponent = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(PlayerPawn);
	if (UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetComponent))
	{
		FCombatTargetChangedDelegate Delegate;
		Delegate.BindDynamic(this, &ThisClass::HandleTargetChanged);
		ICombatTargetManagerInterface::Execute_BindToCombatTargetChangedDelegate(TargetComponent, Delegate);

		const AActor* CurrentTarget = ICombatTargetManagerInterface::Execute_GetCombatTarget(TargetComponent);
		UpdateTargetLockStateAndBroadcast(CurrentTarget);
	}
	else
	{
		UpdateTargetLockStateAndBroadcast(nullptr);
	}
}

void UViewModel_TargetLock::UpdateTargetLockStateAndBroadcast(const AActor* NewCombatTarget)
{
	const bool bNewIsLockedByPlayer = IsValid(NewCombatTarget) && NewCombatTarget == GetCombatActor();
	if (bNewIsLockedByPlayer != bIsLockedByPlayer)
	{
		bIsLockedByPlayer = bNewIsLockedByPlayer;
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(IsLockedByPlayer);
	}
}

void UViewModel_TargetLock::HandleTargetChanged(UActorComponent*, const AActor* NewCombatTarget, const AActor*)
{
	UpdateTargetLockStateAndBroadcast(NewCombatTarget);
}

APlayerController* UViewModel_TargetLock::GetOwningPlayerController() const
{
	return OwningPlayerControllerPtr.IsValid() ? OwningPlayerControllerPtr.Get() : nullptr;
}

void UViewModel_TargetLock::Reset()
{
	UpdateTargetLockStateAndBroadcast(nullptr);
}

void UViewModel_TargetLock::ClearWidgetOwner_Implementation()
{
	const APlayerController* WidgetOwner = GetOwningPlayerController();
	if (IsValid(WidgetOwner))
	{
		const APawn* PlayerPawn = WidgetOwner->GetPawn();
		if (IsValid(PlayerPawn))
		{
			UActorComponent* TargetComponent = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(PlayerPawn);
			if (UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetComponent))
			{
				ICombatTargetManagerInterface::Execute_UnbindFromTargetChangedDelegate(TargetComponent, this);
			}
		}
	}

	OwningPlayerControllerPtr.Reset();
	UpdateTargetLockStateAndBroadcast(nullptr);
}