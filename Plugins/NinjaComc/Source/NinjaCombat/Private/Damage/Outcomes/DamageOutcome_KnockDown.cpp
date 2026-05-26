// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Outcomes/DamageOutcome_KnockDown.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"

UDamageOutcome_KnockDown::UDamageOutcome_KnockDown()
{
	OutcomeTag = Tag_Combat_Damage_Outcome_KnockDown; 
	bExecuteOnClients = true;
}

bool UDamageOutcome_KnockDown::HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
	FDamageOutcomeContext& OutcomeContext) const
{
	if (!IsValid(CombatManager) || !OutcomeContext.NeedsFatalResolution())
	{
		return false;
	}

	if (!CombatManager->OwnerHasAuthority() && !CombatManager->OwnerIsLocallyControlled())
	{
		return false;
	}

	if (!CanResolveKnockDown(CombatManager))
	{
		return false;
	}

	UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(CombatManager->GetOwner());
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		return false;
	}

	if (ICombatDamageManagerInterface::Execute_IsDead(DamageManager) || ICombatDamageManagerInterface::Execute_IsKnockedDown(DamageManager))
	{
		return false;
	}

	COMBAT_LOG_ARGS(Verbose, "%s received fatal damage, entering knocked out state: %s",
		*GetNameSafe(CombatManager->GetOwner()),
		*OutcomeContext.DamageEntry.CapturedSourceTags.ToStringSimple());

	ICombatDamageManagerInterface::Execute_EnterKnockDownState(DamageManager);

	OutcomeContext.ResolvedDamageEventTag = Tag_Combat_Event_KnockedDown;
	OutcomeContext.GameplayCueTags.AddTagFast(Tag_GameplayCue_Combat_KnockedDown);
	OutcomeContext.ResolveFatalHitAndStop();
	return true;
}

bool UDamageOutcome_KnockDown::CanResolveKnockDown(const UNinjaCombatManagerComponent* CombatManager)
{
	if (!IsValid(CombatManager))
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = CombatManager->GetAbilitySystemComponentFromOwner();
	if (!IsValid(AbilitySystemComponent))
	{
		UE_LOG(LogNinjaCombatKnockDown, Warning,
			TEXT("Combatant %s cannot enter knocked down state because no Ability System Component was found."),
			*GetNameSafe(CombatManager->GetOwner()));
		return false;
	}

	bool bDurationAttributeFound = false;
	bool bHealthAttributeFound = false;

	const float KnockDownDuration = AbilitySystemComponent->GetGameplayAttributeValue(
		UNinjaCombatAttributeSet::GetKnockDownDurationAttribute(), bDurationAttributeFound);

	const float HealthRestored = AbilitySystemComponent->GetGameplayAttributeValue(
		UNinjaCombatAttributeSet::GetKnockOutHealthPercentAttribute(), bHealthAttributeFound);

	const bool bKnockedDownDurationSetup = bDurationAttributeFound && KnockDownDuration > 0.f;
	const bool bHealthRestoredSetup = bHealthAttributeFound && HealthRestored > 0.f;

	if (!bKnockedDownDurationSetup || !bHealthRestoredSetup)
	{
		UE_LOG(LogNinjaCombatKnockDown, Warning,
			TEXT("Combatant %s cannot enter knocked down state because attributes are misconfigured: duration set: %s, health restored set: %s"),
			*GetNameSafe(CombatManager->GetOwner()),
			bKnockedDownDurationSetup ? TEXT("yes") : TEXT("no"),
			bHealthRestoredSetup ? TEXT("yes") : TEXT("no"));
	}

	return bKnockedDownDurationSetup && bHealthRestoredSetup;
}
