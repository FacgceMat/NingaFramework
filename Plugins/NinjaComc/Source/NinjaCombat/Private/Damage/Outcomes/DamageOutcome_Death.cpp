// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Outcomes/DamageOutcome_Death.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "Components/NinjaCombatManagerComponent.h"

UDamageOutcome_Death::UDamageOutcome_Death()
{
	OutcomeTag = Tag_Combat_Damage_Outcome_Death; 
	bExecuteOnClients = true;
}

bool UDamageOutcome_Death::HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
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
	
	UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(CombatManager->GetOwner());
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager) || ICombatDamageManagerInterface::Execute_IsDead(DamageManager))
	{
		return false;		
	}

	COMBAT_LOG_ARGS(Verbose, "%s received fatal damage, entering death state: %s",
		*GetNameSafe(CombatManager->GetOwner()),
		*OutcomeContext.DamageEntry.CapturedSourceTags.ToStringSimple());	
	
	ICombatDamageManagerInterface::Execute_EnterDeathState(DamageManager);

	OutcomeContext.ResolvedDamageEventTag = Tag_Combat_Event_Death;
	OutcomeContext.GameplayCueTags.AddTagFast(Tag_GameplayCue_Combat_Death);
	OutcomeContext.ResolveFatalHitAndStop();
	return true;
}
