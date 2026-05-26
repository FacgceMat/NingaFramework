// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/ViewModel_RiposteOpportunity.h"

#include "NinjaCombatDelegates.h"
#include "NinjaCombatFunctionLibrary.h"
#include "Interfaces/Components/CombatParryManagerInterface.h"

void UViewModel_RiposteOpportunity::BindToCombatSystem(AActor* Actor)
{
	UActorComponent* ParryComponent = UNinjaCombatFunctionLibrary::GetParryManagerComponent(Actor);
	if (UNinjaCombatFunctionLibrary::IsValidParryManagerComponent(ParryComponent))
	{
		FRiposteWindowChangedDelegate Delegate;
		Delegate.BindDynamic(this, &ThisClass::HandleRiposteWindowChanged);
		ICombatParryManagerInterface::Execute_BindToRiposteWindowChangedDelegate(ParryComponent, Delegate);

		const bool bCurrentlyInWindow = ICombatParryManagerInterface::Execute_InRiposteWindow(ParryComponent);
		SetInRiposteWindow(bCurrentlyInWindow);
	}
}

void UViewModel_RiposteOpportunity::UnbindFromCombatSystem(AActor* OldActor)
{
	UActorComponent* ParryComponent = UNinjaCombatFunctionLibrary::GetParryManagerComponent(OldActor);
	if (UNinjaCombatFunctionLibrary::IsValidParryManagerComponent(ParryComponent))
	{
		ICombatParryManagerInterface::Execute_UnbindFromRiposteWindowChangedDelegate(ParryComponent, this);
	}
}

void UViewModel_RiposteOpportunity::SetInRiposteWindow(const bool bNewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(bInRiposteWindow, bNewValue);
}

void UViewModel_RiposteOpportunity::HandleRiposteWindowChanged(UActorComponent* ParryManager, const bool bNewInRiposteWindow)
{
	SetInRiposteWindow(bNewInRiposteWindow);
}
