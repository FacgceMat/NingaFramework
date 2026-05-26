// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/NinjaCombatDamageCosmetics.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"
#include "Engine/HitResult.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"

void UNinjaCombatDamageCosmetics::HandleDamage_Implementation(UActorComponent* DamageManager, const FGameplayCueParameters& Parameters) const
{
}

bool UNinjaCombatDamageCosmetics::IsMeleeDamage(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Melee);
}

bool UNinjaCombatDamageCosmetics::IsRangedDamage(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Ranged);
}

bool UNinjaCombatDamageCosmetics::IsRecurringDamage(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Recurring);
}

bool UNinjaCombatDamageCosmetics::IsBlockedHit(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Blocked);
}

bool UNinjaCombatDamageCosmetics::IsBreakerHit(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Breaker);
}

bool UNinjaCombatDamageCosmetics::IsStaggerHit(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Stagger);
}

bool UNinjaCombatDamageCosmetics::IsCriticalHit(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Critical);
}

bool UNinjaCombatDamageCosmetics::IsFatalHit(const FGameplayCueParameters& Parameters)
{
	return Parameters.AggregatedSourceTags.HasTagExact(Tag_Combat_Effect_Damage_Fatal);
}

bool UNinjaCombatDamageCosmetics::IsDead(const FGameplayCueParameters& Parameters)
{
	return Parameters.OriginalTag == Tag_GameplayCue_Combat_Death;
}

bool UNinjaCombatDamageCosmetics::IsSourceAuthoritative(const FGameplayCueParameters& Parameters)
{
	const AActor* Instigator = Parameters.GetInstigator();
	return IsValid(Instigator) && Instigator->HasAuthority(); 
}

bool UNinjaCombatDamageCosmetics::IsSourceLocallyController(const FGameplayCueParameters& Parameters)
{
	const AActor* Instigator = Parameters.GetInstigator();

	if (Instigator->IsA(APawn::StaticClass()))
	{
		const APawn* InstigatorPawn = Cast<APawn>(Instigator);
		return IsValid(InstigatorPawn) && InstigatorPawn->IsLocallyControlled();
	}

	if (Instigator->IsA(AController::StaticClass()))
	{
		const AController* InstigatorController = Cast<AController>(Instigator);
		return IsValid(InstigatorController) && InstigatorController->IsLocalController();
	}

	return false;
}

bool UNinjaCombatDamageCosmetics::IsTargetAuthoritative(const FGameplayCueParameters& Parameters)
{
	const FHitResult* HitResult = Parameters.EffectContext.GetHitResult();
	if (HitResult)
	{
		const AActor* Target = HitResult->GetActor();
		return IsValid(Target) && Target->HasAuthority(); 	
	}

	return false;
}

bool UNinjaCombatDamageCosmetics::IsTargetLocallyController(const FGameplayCueParameters& Parameters)
{
	const FHitResult* HitResult = Parameters.EffectContext.GetHitResult();
	if (HitResult)
	{
		const APawn* TargetPawn = Cast<APawn>(HitResult->GetActor());
		return IsValid(TargetPawn) && TargetPawn->IsLocallyControlled(); 	
	}

	return false;	
}
