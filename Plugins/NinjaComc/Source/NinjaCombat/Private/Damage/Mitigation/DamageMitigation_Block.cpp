// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Mitigation/DamageMitigation_Block.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLogs.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Kismet/KismetMathLibrary.h"

UDamageMitigation_Block::UDamageMitigation_Block()
{
	MitigationTag = Tag_Combat_Damage_Mitigation_Block;
	MitigationBlockingTags.AddTagFast(Tag_Combat_Effect_Damage_Recurring);
	MitigationBlockingTags.AddTagFast(Tag_Combat_Effect_Damage_Unblockable);
}

bool UDamageMitigation_Block::ApplyMitigation_Implementation(UNinjaCombatManagerComponent* CombatManager,
	const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const
{
	if (!IsValid(CombatManager))
	{
		return false;
	}

	if (!CanBlockHit(CombatManager, Input))
	{
		return false;
	}

	const float Damage = GetRemainingDamage(Output);
	if (Damage <= 0.f)
	{
		return false;
	}

	const float BlockChance = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetBlockChanceAttribute());
	const float BlockMitigation = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetBlockMitigationAttribute());
	if (BlockChance <= 0.f || BlockMitigation <= 0.f)
	{
		return false;
	}

	const float Roll = CombatManager->Roll();
	if (Roll > BlockChance)
	{
		return false;
	}

	const FGameplayAttribute StaminaAttribute = UNinjaCombatAttributeSet::GetStaminaAttribute();
	const float AvailableStamina = GetRemainingResource(Input, Output, StaminaAttribute);
	const float BlockStaminaCostRate = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetBlockStaminaCostRateAttribute());
	
	float DamageMitigated = 0.f;
	if (BlockStaminaCostRate == 0.f)
	{
		DamageMitigated = Damage * BlockMitigation;
	}
	else
	{
		DamageMitigated = FMath::Min(Damage * BlockMitigation, AvailableStamina / BlockStaminaCostRate);
	}

	const float BlockLimit = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetBlockLimitAttribute());
	if (BlockLimit > 0.f)
	{
		DamageMitigated = FMath::Min(DamageMitigated, BlockLimit);
	}

	if (DamageMitigated <= 0.f)
	{
		return false;
	}

	const float MitigationCost = DamageMitigated * BlockStaminaCostRate;
	AddMitigation(Output, DamageMitigated, StaminaAttribute, MitigationCost);

	Output.bIsBlocked = true;

	const float RemainingStamina = GetRemainingResource(Input, Output, StaminaAttribute);
	Output.bIsBreaker = AvailableStamina > 0.f && RemainingStamina <= 0.f;

	UE_LOG(LogNinjaCombatDefenseManager, VeryVerbose, TEXT("Block results for '%s': blocked: %s, breaker %s, cost: %f"),
		*GetNameSafe(CombatManager->GetOwner()),
		Output.bIsBlocked ? TEXT("true") : TEXT("false"),
		Output.bIsBreaker ? TEXT("true") : TEXT("false"),
		MitigationCost);

	return true;
}

bool UDamageMitigation_Block::CanBlockHit(const UNinjaCombatManagerComponent* CombatManager, const FDamageCalculationInput& Input)
{
	if (!IsValid(CombatManager))
	{
		return false;
	}

	const UActorComponent* DefenseManager = UNinjaCombatFunctionLibrary::GetDefenseManagerComponent(CombatManager->GetOwner());
	if (UNinjaCombatFunctionLibrary::IsValidDefenseManagerComponent(DefenseManager))
	{
		if (!ICombatDefenseManagerInterface::Execute_IsBlocking(DefenseManager))
		{
			// The defense manager says we are not currently blocking.
			return false;
		}
	}

	const float BlockAngle = GetSnapshotAttribute(Input, UNinjaCombatAttributeSet::GetBlockAngleAttribute());
	if (FMath::IsNearlyZero(BlockAngle))
	{
		// Block angle is disabled so we are performing a valid block.
		return true;
	}

	const AActor* DamageInstigator = Input.GetDamageInstigator();
	if (!IsValid(DamageInstigator))
	{
		UE_LOG(LogNinjaCombatDefenseManager, Warning, TEXT("Block check found an invalid damage instigator!"));
		return false;
	}

	return IsWithinBlockAngle(CombatManager, DamageInstigator, BlockAngle);
}

bool UDamageMitigation_Block::IsWithinBlockAngle(const UNinjaCombatManagerComponent* CombatManager, const AActor* DamageInstigator, const float BlockAngle)
{
	if (!IsValid(CombatManager))
	{
		return false;
	}

	const AActor* OwnerActor = CombatManager->GetOwner();
	if (!IsValid(OwnerActor))
	{
		UE_LOG(LogNinjaCombatDefenseManager, Warning, TEXT("Block check found a missing combat owner actor!"));
		return false;
	}

	if (!IsValid(DamageInstigator))
	{
		UE_LOG(LogNinjaCombatDefenseManager, Warning, TEXT("Block angle check found an invalid damage instigator!"));
		return false;
	}

	const FVector MyLocation = OwnerActor->GetActorLocation();
	const FVector MyForward = OwnerActor->GetActorForwardVector();
	const FVector EnemyLocation = DamageInstigator->GetActorLocation();

	FVector DirectionToEnemy = EnemyLocation - MyLocation;
	DirectionToEnemy.Normalize();

	const float DotProduct = FVector::DotProduct(MyForward, DirectionToEnemy);
	const float Angle = UKismetMathLibrary::DegAcos(FMath::Clamp(DotProduct, -1.0f, 1.0f));
	return Angle <= BlockAngle;
}