// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Mitigation/DamageMitigation_Defense.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLogs.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Components/NinjaCombatManagerComponent.h"

UDamageMitigation_Defense::UDamageMitigation_Defense()
{
	MitigationTag = Tag_Combat_Damage_Mitigation_Defense;
	MitigationBlockingTags.AddTagFast(Tag_Combat_Effect_Damage_IgnoreDefense);
}

bool UDamageMitigation_Defense::ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
	const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const
{
	if (!IsValid(CombatManager))
	{
		return false;
	}

	const float Damage = GetRemainingDamage(Output);
	if (Damage <= 0.f)
	{
		return false;
	}

	const float DefenseChance = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetDefenseChanceAttribute());
	const float DefenseMitigation = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetDefenseMitigationAttribute());
	if (DefenseChance <= 0.f || DefenseMitigation <= 0.f)
	{
		return false;
	}

	const float Roll = CombatManager->Roll();
	if (Roll > DefenseChance)
	{
		return false;
	}

	const FGameplayAttribute StaminaAttribute = UNinjaCombatAttributeSet::GetStaminaAttribute();
	const float AvailableStamina = GetRemainingResource(Input, Output, StaminaAttribute);

	const float DefenseStaminaCostRate = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetDefenseStaminaCostRateAttribute());
	float DamageMitigated = 0.f;

	if (DefenseStaminaCostRate == 0.f)
	{
		// Mitigating damage is free. Just apply the defense reduction to the incoming damage.
		DamageMitigated = Damage * DefenseMitigation;
	}
	else
	{
		// The amount damage we can actually mitigate is constrained by both our current Defense attribute
		// and the amount of available Stamina. Whichever is the smallest is used for the mitigation.		
		DamageMitigated = FMath::Min(Damage * DefenseMitigation, AvailableStamina / DefenseStaminaCostRate);
	}

	const float DefenseLimit = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetDefenseLimitAttribute());
	if (DefenseLimit > 0.f)
	{
		// We have a defense limit, so apply to the mitigated the damage, before calculating the cost.
		DamageMitigated = FMath::Min(DamageMitigated, DefenseLimit);
	}

	if (DamageMitigated <= 0.f)
	{
		return false;
	}

	const float MitigationCost = DamageMitigated * DefenseStaminaCostRate;
	AddMitigation(Output, DamageMitigated, StaminaAttribute, MitigationCost);

	Output.bIsDefended = true;
	
	UE_LOG(LogNinjaCombatDefenseManager, VeryVerbose, TEXT("Defense results for '%s': defended: %s, cost: %f"),
		*GetNameSafe(CombatManager->GetOwner()), Output.bIsDefended ? TEXT("true") : TEXT("false"), MitigationCost);	
	
	return true;
}
