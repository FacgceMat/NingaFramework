// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Mitigation/DamageMitigation_ModifierInterface.h"

#include "NinjaCombatLogs.h"
#include "NinjaCombatTags.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/GameStateBase.h"
#include "Interfaces/CombatDamageModifierInterface.h"
#include "Types/FDamageCalculation.h"

namespace ModifierInterfaceMitigation
{
	bool ApplyModifierFromObject(const UObject* ModifierObject, const AActor* Instigator, const AActor* Target,
		const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags,
		float& Damage, FDamageCalculationOutput& Output)
	{
		if (!IsValid(ModifierObject) || !ModifierObject->Implements<UCombatDamageModifierInterface>())
		{
			return false;
		}

		bool bModifiedOutput = false;

		const bool bCancelled = ICombatDamageModifierInterface::Execute_ShouldCancelDamage(
			ModifierObject, Damage, Instigator, Target, SourceTags, TargetTags);

		if (bCancelled)
		{
			UE_LOG(LogNinjaCombatDefenseManager, VeryVerbose, 
				TEXT("Damage cancelled by '%s' for '%s'."), 
				*GetNameSafe(ModifierObject), *GetNameSafe(Target));

			Output.bIsCancelled = true;
			bModifiedOutput = true;
		}

		const float ModifiedDamage = ICombatDamageModifierInterface::Execute_ModifyDamage(
			ModifierObject, Damage, Instigator, Target, SourceTags, TargetTags);

		if (!FMath::IsNearlyEqual(Damage, ModifiedDamage))
		{
			UE_LOG(LogNinjaCombatDefenseManager, VeryVerbose,
				TEXT("Damage modified by '%s' for '%s': %f -> %f."),
				*GetNameSafe(ModifierObject), *GetNameSafe(Target), Damage, ModifiedDamage);

			Damage = ModifiedDamage;
			Output.ModifiedDamage = ModifiedDamage;
			Output.bIsModified = true;
			bModifiedOutput = true;
		}

		return bModifiedOutput;
	}
}

UDamageMitigation_ModifierInterface::UDamageMitigation_ModifierInterface()
{
	MitigationTag = Tag_Combat_Damage_Mitigation_ModifierInterface;
}

bool UDamageMitigation_ModifierInterface::ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager, const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const
{
	if (!IsValid(CombatManager))
	{
		return false;
	}
	
	const UWorld* World = CombatManager->GetWorld();
	if (!IsValid(World))
	{
		return false;
	}

	using namespace ModifierInterfaceMitigation;

	bool bModifiedOutput = false;
	float Damage = GetRemainingDamage(Output);
	
	const AActor* Instigator = Input.GetDamageInstigator();
	const AActor* Target = Input.GetTargetActor();
	
	const FGameplayTagContainer& SourceTags = Input.SourceTags;
	const FGameplayTagContainer& TargetTags = Input.TargetTags;
	
	TArray<UObject*> Candidates = GatherModifierCandidates(CombatManager);

	for (const UObject* Candidate : Candidates)
	{
		bModifiedOutput |= ApplyModifierFromObject(Candidate, Instigator, Target, SourceTags, TargetTags, Damage, Output);
		if (Output.bIsCancelled)
		{
			return true;
		}
	}
	
	return bModifiedOutput;
}

TArray<UObject*> UDamageMitigation_ModifierInterface::GatherModifierCandidates_Implementation(
	const UNinjaCombatManagerComponent* CombatManager) const
{
	if (!IsValid(CombatManager))
	{
		return TArray<UObject*>();
	}
	
	const UWorld* World = CombatManager->GetWorld();
	if (!IsValid(World))
	{
		return TArray<UObject*>();
	}
	
	AGameModeBase* GameMode = World->GetAuthGameMode();
	AGameStateBase* GameState = World->GetGameState();
	
	TArray<UObject*> Candidates;
	Candidates.Add(GameMode);
	Candidates.Add(GameState);
	return Candidates;
}
