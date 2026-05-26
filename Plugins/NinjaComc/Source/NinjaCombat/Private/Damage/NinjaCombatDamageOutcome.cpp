// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/NinjaCombatDamageOutcome.h"

#include "Components/NinjaCombatManagerComponent.h"

void UNinjaCombatDamageOutcome::Execute(UNinjaCombatManagerComponent* CombatManager, FDamageOutcomeContext& OutcomeContext) const
{
	if (!IsValid(CombatManager))
	{
		return;
	}

	const bool bOwnerHasAuthority = CombatManager->OwnerHasAuthority(); 
	if (!bExecuteOnClients && !bOwnerHasAuthority)
	{
		return;
	}

	if (HandleDamage(CombatManager, OutcomeContext))
	{
		OutcomeContext.OutcomeTags.AddTag(OutcomeTag);
	}
}

bool UNinjaCombatDamageOutcome::HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager, FDamageOutcomeContext& OutcomeContext) const
{
	return false;
}

bool UNinjaCombatDamageOutcome::IsFatalHit(const FDamageEntry& DamageEntry)
{
	return DamageEntry.IsFatalHit();
}

bool UNinjaCombatDamageOutcome::IsBlockedHit(const FDamageEntry& DamageEntry)
{
	return DamageEntry.IsBlockedHit();
}

bool UNinjaCombatDamageOutcome::IsCriticalHit(const FDamageEntry& DamageEntry)
{
	return DamageEntry.IsCriticalHit();
}
