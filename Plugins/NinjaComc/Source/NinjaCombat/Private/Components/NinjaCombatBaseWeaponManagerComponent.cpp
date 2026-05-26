// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatBaseWeaponManagerComponent.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/CombatWeaponInterface.h"

void UNinjaCombatBaseWeaponManagerComponent::BeginPlay()
{
	Super::BeginPlay();
	BindToCombatSystem(GetOwner());
}

void UNinjaCombatBaseWeaponManagerComponent::BindToCombatSystem(AActor* CombatSystemOwner)
{
	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(CombatSystemOwner);
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
	{
		FOwnerDiedDelegate DeathDelegate;
		DeathDelegate.BindDynamic(this, &ThisClass::HandleOwnerDeath);
		ICombatDamageManagerInterface::Execute_BindToOwnerDiedDelegate(DamageComponent, DeathDelegate);

		FOwnerDiedDelegate FinishedDyingDelegate;
		FinishedDyingDelegate.BindDynamic(this, &ThisClass::HandleOwnerFinishedDying);
		ICombatDamageManagerInterface::Execute_BindToOwnerFinishedDyingDelegate(DamageComponent, FinishedDyingDelegate);
	}
}

AActor* UNinjaCombatBaseWeaponManagerComponent::GetWeapon_Implementation(const FGameplayTagQuery& WeaponQuery) const
{
	checkNoEntry()
	return nullptr;
}

void UNinjaCombatBaseWeaponManagerComponent::HandleOwnerDeath_Implementation(AActor* Actor)
{
}

void UNinjaCombatBaseWeaponManagerComponent::HandleOwnerFinishedDying_Implementation(AActor* Actor)
{
}

AActor* UNinjaCombatBaseWeaponManagerComponent::SpawnWeaponActor_Implementation(const TSubclassOf<AActor> WeaponClass)
{
	if (WeaponClass == nullptr)
	{
		COMBAT_LOG(Warning, "Null weapon class!");
		return nullptr;
	}

	if (!WeaponClass->ImplementsInterface(UCombatWeaponInterface::StaticClass()))
	{
		COMBAT_LOG_ARGS(Warning, "Actor Class %s does not implement Weapon Combat Interface!", *GetNameSafe(WeaponClass));
		return nullptr;
	}
	
	UWorld* World = GetOwner()->GetWorld();
	if (IsValid(World))
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = GetOwner();
		SpawnParameters.Instigator = Cast<APawn>(GetOwner());
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		return World->SpawnActor<AActor>(WeaponClass, SpawnParameters);
	}

	return nullptr;
}