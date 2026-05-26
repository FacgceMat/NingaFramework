// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatManagerComponent.h"

void UNinjaCombatManagerComponent::BindToBlockingStateChangedDelegate_Implementation(const FBlockingStateChangedDelegate& Delegate)
{
	DynamicBlockingStateChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToInvulnerabilityStateChangedDelegate_Implementation(const FInvulnerabilityStateChangedDelegate& Delegate)
{
	DynamicInvulnerabilityStateChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToCombatTargetChangedDelegate_Implementation(const FCombatTargetChangedDelegate& Delegate)
{
	OnCombatTargetChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToStaggerStateChangedDelegate_Implementation(const FStaggeredStateChangedDelegate& Delegate)
{
	DynamicStaggerStateChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToParryAttackerWindowChangedDelegate_Implementation(const FParryWindowChangedDelegate& Delegate)
{
	DynamicParryAttackerWindowChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToParryVictimWindowChangedDelegate_Implementation(const FParryWindowChangedDelegate& Delegate)
{
	DynamicParryVictimWindowChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToRiposteWindowChangedDelegate_Implementation(const FRiposteWindowChangedDelegate& Delegate)
{
	DynamicRiposteWindowChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToDamageReceivedDelegate_Implementation(const FDamageReceivedDelegate& Delegate)
{
	DynamicOnDamageReceived.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToKnockedDownStateChangedDelegate_Implementation(const FKnockedDownStateChangedDelegate& Delegate)
{
	DynamicKnockedDownStateChanged.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToOwnerDiedDelegate_Implementation(const FOwnerDiedDelegate& Delegate)
{
	DynamicOwnerStartedDying.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::BindToOwnerFinishedDyingDelegate_Implementation(const FOwnerDiedDelegate& Delegate)
{
	DynamicOwnerFinishedDying.AddUnique(Delegate);
}

void UNinjaCombatManagerComponent::UnbindFromBlockingStateChangedDelegate_Implementation(const UObject* Source)
{
	DynamicBlockingStateChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromInvulnerabilityStateChangedDelegate_Implementation(const UObject* Source)
{
	DynamicInvulnerabilityStateChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromStaggerStateChangedDelegate_Implementation(const UObject* Source)
{
	DynamicStaggerStateChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromParryAttackerWindowChangedDelegate_Implementation(const UObject* Source)
{
	DynamicParryAttackerWindowChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromParryVictimWindowChangedDelegate_Implementation(const UObject* Source)
{
	DynamicParryVictimWindowChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromRiposteWindowChangedDelegate_Implementation(const UObject* Source)
{
	DynamicRiposteWindowChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromTargetChangedDelegate_Implementation(const UObject* Source)
{
	OnCombatTargetChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromDamageReceivedDelegate_Implementation(const UObject* Source)
{
	DynamicOnDamageReceived.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromKnockedDownStateChangedDelegate_Implementation(const UObject* Source)
{
	DynamicKnockedDownStateChanged.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromOwnerDiedDelegate_Implementation(const UObject* Source)
{
	DynamicOwnerStartedDying.RemoveAll(Source);
}

void UNinjaCombatManagerComponent::UnbindFromOwnerFinishedDyingDelegate_Implementation(const UObject* Source)
{
	DynamicOwnerFinishedDying.RemoveAll(Source);
}