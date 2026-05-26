// Ninja Bear Studio Inc., all rights reserved.
#include "Interfaces/CombatMeleeInterface.h"

#include "NiagaraComponent.h"
#include "NinjaCombatTags.h"
#include "Components/MeshComponent.h"
#include "Components/ShapeComponent.h"
#include "GameFramework/Actor.h"

UMeshComponent* ICombatMeleeInterface::GetMeleeMesh_Implementation() const
{
	const AActor* SelfActor = Cast<AActor>(this);

	const FName Tag = Tag_Combat_Component_MeleeScanSource.GetTag().GetTagName();
	return SelfActor->FindComponentByTag<UMeshComponent>(Tag);
}

UMeshComponent* ICombatMeleeInterface::GetMeleeMeshByTag_Implementation(const FGameplayTag ComponentTag) const
{
	if (ComponentTag.IsValid())
	{
		return nullptr;	
	}
	
	const AActor* SelfActor = Cast<AActor>(this);
	return SelfActor->FindComponentByTag<UMeshComponent>(ComponentTag.GetTagName());
}

UShapeComponent* ICombatMeleeInterface::GetMeleeOverlap_Implementation() const
{
	const AActor* SelfActor = Cast<AActor>(this);

	const FName Tag = Tag_Combat_Component_MeleeScanOverlap.GetTag().GetTagName();
	return SelfActor->FindComponentByTag<UShapeComponent>(Tag);
}

UShapeComponent* ICombatMeleeInterface::GetMeleeOverlapByTag_Implementation(const FGameplayTag ComponentTag) const
{
	if (ComponentTag.IsValid())
	{
		return nullptr;	
	}
	
	const AActor* SelfActor = Cast<AActor>(this);
	return SelfActor->FindComponentByTag<UShapeComponent>(ComponentTag.GetTagName());
}

TSubclassOf<UGameplayEffect> ICombatMeleeInterface::GetHitEffectClass_Implementation() const
{
	// A melee hit effect is not required and may be provided by the Ability.
	return nullptr;
}

float ICombatMeleeInterface::GetHitEffectLevel_Implementation() const
{
	// A melee hit effect level is not required and may be provided by the ability.
	// Returning zero or negative values will discard the output and use the Ability's value instead.
	return 0.f;
}

bool ICombatMeleeInterface::GetDamage_Implementation(float& OutDamage) const
{
	// By default, damage is set via Gameplay Effects.
	return false;
}

bool ICombatMeleeInterface::GetPoiseConsumption_Implementation(float& OutPoiseConsumption) const
{
	// By default, poise consumption is set via Gameplay Effects.
	return false;
}

TArray<UNiagaraComponent*> ICombatMeleeInterface::GetAttackTrails_Implementation() const
{
	const AActor* SelfActor = Cast<AActor>(this);
	if (IsValid(SelfActor))
	{
		const FName Tag = Tag_Combat_Component_WeaponTrail.GetTag().GetTagName();
		const TInlineComponentArray<UNiagaraComponent*> Trails(SelfActor);
		return Trails.FilterByPredicate([Tag](const UNiagaraComponent* Component){ return Component->ComponentHasTag(Tag); });	
	}
	
	return TArray<UNiagaraComponent*>();
}

float ICombatMeleeInterface::GetMeleeHitPhysicalStrength_Implementation() const
{
	return 10000.f;
}

TArray<UNiagaraComponent*> ICombatMeleeInterface::GetImpactTrails_Implementation() const
{
	const AActor* SelfActor = Cast<AActor>(this);
	if (IsValid(SelfActor))
	{
		const FName Tag = Tag_Combat_Component_ImpactTrail.GetTag().GetTagName();
		const TInlineComponentArray<UNiagaraComponent*> Trails(SelfActor);
		return Trails.FilterByPredicate([Tag](const UNiagaraComponent* Component){ return Component->ComponentHasTag(Tag); });	
	}
	
	return TArray<UNiagaraComponent*>();	
}
