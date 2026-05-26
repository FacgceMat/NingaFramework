// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatInventoryAmmoAdapterComponent.h"

#include "NinjaCombatFirearmTags.h"
#include "Types/FCombatInventoryFunctionLibrary.h"

UNinjaCombatInventoryAmmoAdapterComponent::UNinjaCombatInventoryAmmoAdapterComponent()
{
	InventoryBindings = 0;
	
	const FGameplayTagContainer AllAmmoTypes = FGameplayTagContainer(Tag_Combat_Item_Type_Ammo);
	AllAmmoTypesQuery = FGameplayTagQuery::MakeQuery_MatchAllTags(AllAmmoTypes);
}

int32 UNinjaCombatInventoryAmmoAdapterComponent::GetAvailableAmmo_Implementation(const FGameplayTagQuery& AmmoQuery) const
{
	const AActor* InventoryOwner = GetOwner();
	return FCombatInventoryFunctionLibrary::ComputeFlattenedTotalStackFromQuery(InventoryOwner, AmmoQuery);
}

int32 UNinjaCombatInventoryAmmoAdapterComponent::TakeAmmo_Implementation(const FGameplayTagQuery& AmmoQuery, const int32 Amount)
{
	const AActor* InventoryOwner = GetOwner();
	return FCombatInventoryFunctionLibrary::TryTakeFromStacksSmallerFirst(InventoryOwner, AmmoQuery, Amount);
}

void UNinjaCombatInventoryAmmoAdapterComponent::BindToAvailableAmmoChangedDelegate_Implementation(const FAvailableAmmoChangedDelegate& Delegate)
{
	// Do this as late as a possible to avoid unnecessary bindings.
	if (InventoryBindings == 0)
	{
		AActor* InventoryOwner = GetOwner();
		const FName CallbackFunctionName = GET_FUNCTION_NAME_CHECKED(ThisClass, HandleAmmoStackUpdated);
		FCombatInventoryFunctionLibrary::ObserveItemStacksByQuery(InventoryOwner, AllAmmoTypesQuery, this, CallbackFunctionName);
	}
	
	Super::BindToAvailableAmmoChangedDelegate_Implementation(Delegate);
	InventoryBindings++;
}

void UNinjaCombatInventoryAmmoAdapterComponent::UnbindFromAvailableAmmoChangedDelegate_Implementation(const UObject* Source)
{
	Super::UnbindFromAvailableAmmoChangedDelegate_Implementation(Source);
	
	InventoryBindings = FMath::Max(InventoryBindings - 1, 0);
	if (InventoryBindings == 0)
	{
		AActor* InventoryOwner = GetOwner();
		FCombatInventoryFunctionLibrary::StopObservingItemStacks(InventoryOwner, this);
	}
}

// ReSharper disable once CppMemberFunctionMayBeConst
// ReSharper disable once CppPassValueParameterByConstReference
void UNinjaCombatInventoryAmmoAdapterComponent::HandleAmmoStackUpdated(const FGameplayTagContainer AmmoTags, const int32 Amount)
{
	OnAvailableAmmoChanged.Broadcast(AmmoTags, Amount);
}
