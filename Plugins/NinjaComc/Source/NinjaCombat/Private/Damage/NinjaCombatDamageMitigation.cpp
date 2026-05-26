// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/NinjaCombatDamageMitigation.h"

#include "Types/FDamageCalculation.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UNinjaCombatDamageMitigation::UNinjaCombatDamageMitigation()
{
	MitigationTag = FGameplayTag::EmptyTag;
	MitigationBlockingTags = FGameplayTagContainer::EmptyContainer; 
}

bool UNinjaCombatDamageMitigation::MitigateDamage(UNinjaCombatManagerComponent* CombatManager,
	const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const
{
	if (!CanApplyMitigation(Input))
	{
		return false;
	}
	
	return ApplyMitigation(CombatManager, Input, Output);
}

bool UNinjaCombatDamageMitigation::CanApplyMitigation(const FDamageCalculationInput& Input) const
{
	const FGameplayTagContainer& SourceTags = Input.SourceTags;
	return MitigationBlockingTags.IsEmpty() || !SourceTags.HasAnyExact(MitigationBlockingTags);
}

bool UNinjaCombatDamageMitigation::ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
	const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const
{
	return false;
}

float UNinjaCombatDamageMitigation::GetOriginalDamage(const FDamageCalculationOutput& Output)
{
	return Output.OriginalDamage;
}

float UNinjaCombatDamageMitigation::GetRemainingDamage(const FDamageCalculationOutput& Output)
{
	return Output.GetAppliedDamage();
}

float UNinjaCombatDamageMitigation::GetSnapshotAttribute(const FDamageCalculationInput& Input, const FGameplayAttribute& Attribute)
{
	return Input.GetAttributeValue(Attribute);
}

float UNinjaCombatDamageMitigation::GetRemainingResource(const FDamageCalculationInput& Input, const FDamageCalculationOutput& Output, const FGameplayAttribute& Attribute)
{
	const float Initial = Input.GetAttributeValue(Attribute);
	return Output.GetRemainingResource(Attribute, Initial);	
}

void UNinjaCombatDamageMitigation::AddMitigation(FDamageCalculationOutput& Output, const float DamageReduced, const FGameplayAttribute& ResourceAttribute, const float ResourceCost) const
{
	if (DamageReduced <= 0.f && ResourceCost <= 0.f)
	{
		return;
	}

	FDamageMitigationEntry Entry;
	Entry.MitigationTag = MitigationTag;

	if (DamageReduced > 0.f)
	{
		Entry.DamageReduced = DamageReduced;
	}

	if (ResourceAttribute.IsValid() && ResourceCost > 0.f)
	{
		Entry.ResourceCosts.Add(ResourceAttribute, ResourceCost);
	}

	Output.AddMitigation(Entry);	
}

void UNinjaCombatDamageMitigation::AddDamageMitigation(FDamageCalculationOutput& Output, const float DamageReduced) const
{
	if (DamageReduced <= 0.f)
	{
		return;
	}

	FDamageMitigationEntry Entry;
	Entry.MitigationTag = MitigationTag;
	Entry.DamageReduced = DamageReduced;
	Output.AddMitigation(Entry);
}

void UNinjaCombatDamageMitigation::AddResourceCost(FDamageCalculationOutput& Output, const FGameplayAttribute& Attribute, const float Cost) const
{
	if (Cost <= 0.f)
	{
		return;
	}

	FDamageMitigationEntry Entry;
	Entry.MitigationTag = MitigationTag;
	Entry.ResourceCosts.Add(Attribute, Cost);

	Output.AddMitigation(Entry);	
}

// ReSharper disable once CppUE4BlueprintCallableFunctionMayBeStatic
void UNinjaCombatDamageMitigation::CancelDamage(FDamageCalculationOutput& Output) const
{
	Output.bIsCancelled = true;
}

#if WITH_EDITOR
EDataValidationResult UNinjaCombatDamageMitigation::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);
	if (!MitigationTag.IsValid())
	{
		const FText Message = NSLOCTEXT("DamageMitigationNamespace", "MissingTag", "Mitigation Tag must be set!");
		Context.AddError(Message);
		Result = EDataValidationResult::Invalid;
	}
	return Result;
}
#endif
