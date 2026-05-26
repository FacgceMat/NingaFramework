// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/ViewModel_KnockedDownState.h"

#include "NinjaCombatDelegates.h"
#include "NinjaCombatFunctionLibrary.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"

void UViewModel_KnockedDownState::SetIsKnockedDown(const bool bNewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(bIsKnockedDown, bNewValue);
}

void UViewModel_KnockedDownState::SetDuration(const float NewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(Duration, NewValue);
}

void UViewModel_KnockedDownState::BindAttributes(UAbilitySystemComponent* AbilitySystemComponent)
{
	Super::BindAttributes(AbilitySystemComponent);
	BindAttribute(AbilitySystemComponent, UNinjaCombatAttributeSet::GetKnockDownDurationAttribute(), [this](const float Value){ SetDuration(Value); });
}

void UViewModel_KnockedDownState::OnAttributeChanged(const FOnAttributeChangeData& AttributeChangeData)
{
	Super::OnAttributeChanged(AttributeChangeData);
	
	if (AttributeChangeData.Attribute == UNinjaCombatAttributeSet::GetKnockDownDurationAttribute())
	{
		SetDuration(AttributeChangeData.NewValue);
	}	
}

void UViewModel_KnockedDownState::BindToCombatSystem(AActor* CombatActor)
{
	Super::BindToCombatSystem(CombatActor);
	
	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(CombatActor);
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
	{
		FKnockedDownStateChangedDelegate Delegate;
		Delegate.BindDynamic(this, &ThisClass::HandleKnockedDownStateChanged);
		ICombatDamageManagerInterface::Execute_BindToKnockedDownStateChangedDelegate(DamageComponent, Delegate);
		
		const bool bIsCurrentlyKnockedDown = ICombatDamageManagerInterface::Execute_IsStaggered(DamageComponent);
		SetIsKnockedDown(bIsCurrentlyKnockedDown);
	}
}

void UViewModel_KnockedDownState::UnbindFromCombatSystem(AActor* OldActor)
{
	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(OldActor);
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
	{
		ICombatDamageManagerInterface::Execute_UnbindFromKnockedDownStateChangedDelegate(DamageComponent, this);
	}
}

void UViewModel_KnockedDownState::Reset()
{
	SetIsKnockedDown(false);
	SetDuration(0.f);
}

void UViewModel_KnockedDownState::HandleKnockedDownStateChanged(UActorComponent* DamageManager, const bool bNewValue)
{
	SetIsKnockedDown(bNewValue);	
}
