// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatEquipmentAdapterComponent.h"

#include "NinjaCombatLog.h"
#include "GameFramework/Actor.h"
#include "Interfaces/CombatWeaponInterface.h"
#include "Types/FCombatEquipmentFunctionLibrary.h"

AActor* UNinjaCombatEquipmentAdapterComponent::GetWeapon_Implementation(const FGameplayTagQuery& WeaponQuery) const
{
	AActor* WeaponActor = FCombatEquipmentFunctionLibrary::GetEquipmentActorForQuery(GetOwner(), WeaponQuery);
	if (!IsValid(WeaponActor) || !WeaponActor->Implements<UCombatWeaponInterface>())
	{
		COMBAT_LOG_ARGS(Warning, "Unable to find a valid Weapon Actor from query: %s", *WeaponQuery.GetDescription());
		return nullptr;
	}
	
	return WeaponActor;
}
