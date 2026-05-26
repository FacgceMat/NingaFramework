// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Mitigation/DamageMitigation_Absorption.h"

#include "NinjaCombatLogs.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Components/NinjaCombatManagerComponent.h"

UDamageMitigation_Absorption::UDamageMitigation_Absorption()
{
	MitigationTag = Tag_Combat_Damage_Mitigation_Absorption;
	MitigationBlockingTags.AddTagFast(Tag_Combat_Effect_Damage_BypassAbsorption);
}

bool UDamageMitigation_Absorption::ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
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

	const FGameplayAttribute AbsorptionAttribute = UNinjaCombatAttributeSet::GetAbsorptionAttribute();
	const float Absorption = GetSnapshotAttribute(Input, AbsorptionAttribute);
	if (Absorption <= 0.f)
	{
		return false;
	}

	const float EffectiveAbsorption = FMath::Min(Damage, Absorption);
	if (EffectiveAbsorption <= 0.f)
	{
		return false;
	}

	const float RemainingAbsorption = Absorption - EffectiveAbsorption;
	AddMitigation(Output, EffectiveAbsorption, AbsorptionAttribute, EffectiveAbsorption);

	if (EffectiveAbsorption >= Damage)
	{
		Output.bIsFullyAbsorbed = true;
	}
	else
	{
		Output.bIsPartiallyAbsorbed = true;
	}

	if (RemainingAbsorption <= 0.f)
	{
		Output.bHasDepletedAbsorption = true;
	}

	UE_LOG(LogNinjaCombatDefenseManager, VeryVerbose, TEXT("Absorption results for '%s': absorption: %f, remaining: %f"),
		*GetNameSafe(CombatManager->GetOwner()), EffectiveAbsorption, RemainingAbsorption);	
	
	return true;
}
