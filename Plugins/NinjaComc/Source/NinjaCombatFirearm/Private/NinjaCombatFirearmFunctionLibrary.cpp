// Ninja Bear Studio Inc., all rights reserved.
#include "NinjaCombatFirearmFunctionLibrary.h"

#include "NinjaCombatFunctionLibrary.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/CombatWeaponInterface.h"
#include "Interfaces/Components/CombatAmmoStorageInterface.h"
#include "Interfaces/Components/CombatWeaponManagerInterface.h"

UNinjaCombatFirearmComponent* UNinjaCombatFirearmFunctionLibrary::GetFirearmComponent(const AActor* WeaponActor)
{
	if (!IsValid(WeaponActor))
	{
		return nullptr;
	}
	
	return WeaponActor->FindComponentByClass<UNinjaCombatFirearmComponent>(); 
}

UNinjaCombatFirearmComponent* UNinjaCombatFirearmFunctionLibrary::FindFirearmComponent(const AActor* Owner, const FGameplayTagQuery& FirearmQuery)
{
	if (!IsValid(Owner) || FirearmQuery.IsEmpty())
	{
		return nullptr;
	}
	
	const UActorComponent* WeaponManager = UNinjaCombatFunctionLibrary::GetWeaponManagerComponent(Owner);
	if (!UNinjaCombatFunctionLibrary::IsValidWeaponManagerComponent(WeaponManager))
	{
		return nullptr;
	}
	
	const AActor* WeaponActor = ICombatWeaponManagerInterface::Execute_GetWeapon(WeaponManager, FirearmQuery);
	if (!IsValid(WeaponActor))
	{
		return nullptr;
	}
	
	return GetFirearmComponent(WeaponActor);
}

AActor* UNinjaCombatFirearmFunctionLibrary::GetFirearmOwner(const UNinjaCombatFirearmComponent* FirearmComponent)
{
	if (!IsValid(FirearmComponent))
	{
		return nullptr;
	}
	
	AActor* WeaponOwner = nullptr;
	AActor* ComponentOwner = FirearmComponent->GetOwner();

	if (ComponentOwner->Implements<UCombatWeaponInterface>())
	{
		WeaponOwner = ICombatWeaponInterface::Execute_GetWeaponOwner(ComponentOwner);
	}
	else if (ComponentOwner->IsA<APawn>())
	{
		WeaponOwner = ComponentOwner;
	}
	
	return WeaponOwner;	
}

bool UNinjaCombatFirearmFunctionLibrary::TryOverrideInitialAmmo(const AActor* Owner, const int32 InitialAmmo)
{
	if (!IsValid(Owner))
	{
		return false;
	}
	
	UNinjaCombatFirearmComponent* Firearm = GetFirearmComponent(Owner);
	if (!IsValid(Firearm))
	{
		return false;
	}
	
	Firearm->SetAuthoritativeAmmo(InitialAmmo);
	return true;	
}

int32 UNinjaCombatFirearmFunctionLibrary::TryGetAuthoritativeAmmo(const AActor* Owner)
{
	if (!IsValid(Owner))
	{
		return 0;
	}
	
	const UNinjaCombatFirearmComponent* Firearm = GetFirearmComponent(Owner);
	if (!IsValid(Firearm))
	{
		return 0;
	}
	
	return Firearm->GetAuthoritativeAmmo();
}

UActorComponent* UNinjaCombatFirearmFunctionLibrary::GetAmmoStorageComponent(const AActor* Owner)
{
	if (!IsValid(Owner))
	{
		return nullptr;
	}
	
	return Owner->FindComponentByInterface(UCombatAmmoStorageInterface::StaticClass());
}

bool UNinjaCombatFirearmFunctionLibrary::IsValidAmmoStorageComponent(const UActorComponent* ActorComponent)
{
	return IsValid(ActorComponent) && ActorComponent->Implements<UCombatAmmoStorageInterface>();
}
