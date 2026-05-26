// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/ViewModel_Firearm.h"

#include "NinjaCombatFirearmFunctionLibrary.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Interfaces/Components/CombatAmmoStorageInterface.h"

void UViewModel_Firearm::BindToFirearmActor(AActor* WeaponActor)
{
	UNinjaCombatFirearmComponent* NewFirearm = UNinjaCombatFirearmFunctionLibrary::GetFirearmComponent(WeaponActor);
	BindToFirearmComponent(NewFirearm);
}

void UViewModel_Firearm::BindToFirearmComponent(UNinjaCombatFirearmComponent* FirearmComponent)
{
	if (Firearm == FirearmComponent)
	{
		return;
	}

	UnbindFromFirearm();
	
	Firearm = FirearmComponent;
	if (!IsValid(Firearm))
	{
		return;
	}
	
	AmmoChangedHandle = Firearm->OnAmmoChanged.AddUObject(this, &ThisClass::RefreshAmmo);
	
	RefreshAmmo();
	TrySetTotalAvailableAmmo();
	SetHasFirearm(true);
}

void UViewModel_Firearm::BindToCombatSystem(AActor* CombatActor)
{
	UActorComponent* NewAmmoStorage = UNinjaCombatFirearmFunctionLibrary::GetAmmoStorageComponent(CombatActor);
	if (UNinjaCombatFirearmFunctionLibrary::IsValidAmmoStorageComponent(NewAmmoStorage))
	{
		AmmoStorage = NewAmmoStorage;
		TrySetTotalAvailableAmmo();
		
		FAvailableAmmoChangedDelegate OnAmmoChangedDelegate; 
		OnAmmoChangedDelegate.BindDynamic(this, &ThisClass::HandleAmmoChanged);
		ICombatAmmoStorageInterface::Execute_BindToAvailableAmmoChangedDelegate(AmmoStorage, OnAmmoChangedDelegate);
	}
}

void UViewModel_Firearm::UnbindFromCombatSystem(AActor* CombatActor)
{
	if (UNinjaCombatFirearmFunctionLibrary::IsValidAmmoStorageComponent(AmmoStorage))
	{
		ICombatAmmoStorageInterface::Execute_UnbindFromAvailableAmmoChangedDelegate(AmmoStorage, this);
	}
	AmmoStorage = nullptr;
}

void UViewModel_Firearm::TrySetTotalAvailableAmmo()
{
	if (IsValid(AmmoStorage) && IsValid(Firearm))
	{
		const int32 TotalAmmo = ICombatAmmoStorageInterface::Execute_GetAvailableAmmo(AmmoStorage, Firearm->GetAmmoQuery());
		SetTotalAvailableAmmo(TotalAmmo);	
	}
}

void UViewModel_Firearm::BeginDestroy()
{
	UnbindFromFirearm();
	Super::BeginDestroy();
}

void UViewModel_Firearm::RefreshAmmo()
{
	if (!Firearm)
	{
		return;
	}

	const int32 NewAmmo = Firearm->GetCurrentAmmo();
	const int32 NewLimit = Firearm->GetAmmoLimit();
	const float NewPercent = NewLimit > 0 ? FMath::Clamp(NewAmmo / NewLimit, 0.f, 1.f) : 0.f;

	SetCurrentAmmo(NewAmmo);
	SetAmmoLimit(NewLimit);
	SetAmmoPercent(NewPercent);
}

void UViewModel_Firearm::SetHasFirearm(const bool bNewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(bHasFirearm, bNewValue);
}

void UViewModel_Firearm::SetCurrentAmmo(const int32 NewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(CurrentAmmo, NewValue);
}

void UViewModel_Firearm::SetAmmoLimit(const int32 NewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(AmmoLimit, NewValue);
}

void UViewModel_Firearm::SetTotalAvailableAmmo(const int32 NewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(TotalAvailableAmmo, NewValue);
}

void UViewModel_Firearm::SetAmmoPercent(const float NewValue)
{
	UE_MVVM_SET_PROPERTY_VALUE(AmmoPercent, NewValue);
}

void UViewModel_Firearm::UnbindFromFirearm()
{
	if (IsValid(Firearm) && AmmoChangedHandle.IsValid())
	{
		Firearm->OnFirearmRepDataChanged.Remove(AmmoChangedHandle);
	}
	
	SetHasFirearm(false);
	
	Firearm = nullptr;
	AmmoChangedHandle.Reset();
}

// ReSharper disable once CppPassValueParameterByConstReference
void UViewModel_Firearm::HandleAmmoChanged(const FGameplayTagContainer AmmoTags, const int AmmoCount)
{
	if (!IsValid(Firearm))
	{
		return;
	}
	
	if (AmmoTags.MatchesQuery(Firearm->GetAmmoQuery()))
	{
		SetTotalAvailableAmmo(AmmoCount);
	}
}
