// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Mitigation/DamageMitigation_Armor.h"

#include "NinjaCombatLogs.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Components/NinjaCombatManagerComponent.h"

UDamageMitigation_Armor::UDamageMitigation_Armor()
{
	MitigationTag = Tag_Combat_Damage_Mitigation_Armor;
	MitigationBlockingTags.AddTagFast(Tag_Combat_Effect_Damage_IgnoreArmor);
}

bool UDamageMitigation_Armor::ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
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

	const float ArmorReduction = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetArmorReductionAttribute());
	if (ArmorReduction <= 0.f)
	{
		return false;
	}

	const float DamageMitigated = FMath::Min(Damage, ArmorReduction);
	if (DamageMitigated <= 0.f)
	{
		return false;
	}

	AddDamageMitigation(Output, DamageMitigated);
	
	UE_LOG(LogNinjaCombatDefenseManager, VeryVerbose, TEXT("Armor mitigation results for '%s': reduction: %f"),
		*GetNameSafe(CombatManager->GetOwner()), DamageMitigated);		
	
	return true;
}
