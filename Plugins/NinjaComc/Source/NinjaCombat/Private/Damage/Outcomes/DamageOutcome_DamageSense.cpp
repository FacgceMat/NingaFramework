// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Outcomes/DamageOutcome_DamageSense.h"

#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Perception/AISense_Damage.h"

UDamageOutcome_DamageSense::UDamageOutcome_DamageSense()
{
	OutcomeTag = Tag_Combat_Damage_Outcome_DamageSense; 
	bExecuteOnClients = false;
	DamageValueMode = EDamageSenseValueMode::Normalized;
	NormalizationAttribute = UNinjaCombatAttributeSet::GetMaxHealthTotalAttribute();
}

bool UDamageOutcome_DamageSense::HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
	FDamageOutcomeContext& OutcomeContext) const
{
	check(IsValid(CombatManager) && CombatManager->OwnerHasAuthority());
	
	UWorld* World = CombatManager->GetWorld();
	if (!IsValid(World))
	{
		return false;
	}
	
	if (IsPlayerControlledPawn(CombatManager))
	{
		return false;
	}
	
	float DamageApplied = OutcomeContext.DamageEntry.GetDamageApplied();
	if (FMath::IsNearlyZero(DamageApplied))
	{
		return false;
	}
	
	AActor* DamageInstigator = OutcomeContext.DamageEntry.GetDamageInstigator();
	AActor* DamagedActor = CombatManager->GetOwner();
	if (!IsValid(DamageInstigator) || !IsValid(DamagedActor))
	{
		return false;
	}

	// Normalize and clamp damage if requested.
	if (DamageValueMode != EDamageSenseValueMode::RawValue && NormalizationAttribute.IsValid())
	{
		const UAbilitySystemComponent* AbilityComponent = CombatManager->GetAbilitySystemComponentFromOwner();
		if (IsValid(AbilityComponent))
		{
			const float BaseValue = AbilityComponent->GetNumericAttribute(NormalizationAttribute);
			if (BaseValue > KINDA_SMALL_NUMBER)
			{
				DamageApplied = DamageApplied / BaseValue;
				if (DamageValueMode == EDamageSenseValueMode::NormalizedAndClamped)
				{
					DamageApplied = FMath::Clamp(DamageApplied, 0.f, 1.f);
				}	
			}
		}
	}	
	
	const FVector EventLocation = DamageInstigator->GetActorLocation();
	
	FVector HitLocation = DamagedActor->GetActorLocation();
	const FHitResult* Hit = OutcomeContext.DamageEntry.EffectContext.GetHitResult();
	if (Hit)
	{
		HitLocation = Hit->ImpactPoint;
	}
		
	UAISense_Damage::ReportDamageEvent(World, DamagedActor, DamageInstigator, DamageApplied, EventLocation, HitLocation);
	return true;
}

bool UDamageOutcome_DamageSense::IsPlayerControlledPawn(const UNinjaCombatManagerComponent* CombatManager)
{
	const APawn* Pawn = Cast<APawn>(CombatManager->GetOwner());
	return IsValid(Pawn) && Pawn->IsPlayerControlled();
}
