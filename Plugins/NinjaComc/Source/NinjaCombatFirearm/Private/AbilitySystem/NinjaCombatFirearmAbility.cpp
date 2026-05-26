// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/NinjaCombatFirearmAbility.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Interfaces/Components/CombatWeaponManagerInterface.h"

UNinjaCombatFirearmAbility::UNinjaCombatFirearmAbility(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	WeaponQuery = FGameplayTagQuery::EmptyQuery;
	ActivationBlockedTags.AddTag(Tag_Combat_State_Dead);
}

AActor* UNinjaCombatFirearmAbility::GetRangedWeapon() const
{
	return RangedWeapon;
}

UNinjaCombatFirearmComponent* UNinjaCombatFirearmAbility::GetFirearmComponent() const
{
	return FirearmComponent;
}

void UNinjaCombatFirearmAbility::FindAndCacheRangedWeapon(const FGameplayEventData* TriggerEventData)
{
	if (TriggerEventData)
	{
		const UObject* OptionalObject = TriggerEventData->OptionalObject; 
		if (IsValid(OptionalObject) && OptionalObject->IsA<UNinjaCombatFirearmComponent>())
		{
			const UNinjaCombatFirearmComponent* ConstFirearmComponent = Cast<UNinjaCombatFirearmComponent>(OptionalObject); 
			FirearmComponent = const_cast<UNinjaCombatFirearmComponent*>(ConstFirearmComponent);
			RangedWeapon = FirearmComponent->GetOwner();
			return;
		}	
	}
	
	if (!WeaponQuery.IsEmpty())
	{
		const UActorComponent* WeaponManager = GetWeaponManagerComponentFromActorInfo();
		if (UNinjaCombatFunctionLibrary::IsValidWeaponManagerComponent(WeaponManager))
		{
			RangedWeapon = ICombatWeaponManagerInterface::Execute_GetWeapon(WeaponManager, WeaponQuery);
			if (IsValid(RangedWeapon))
			{
				FirearmComponent = RangedWeapon->FindComponentByClass<UNinjaCombatFirearmComponent>();
			}
		}	
	}
}

bool UNinjaCombatFirearmAbility::CreateSpecHandle(const TSubclassOf<UGameplayEffect>& EffectClass, FGameplayEffectSpecHandle& OutEffectSpecHandle) const
{
	check(EffectClass);
	if (!IsValid(RangedWeapon) || !IsValid(FirearmComponent))
	{
		return false;
	}
	
	OutEffectSpecHandle = MakeOutgoingGameplayEffectSpec(EffectClass, GetAbilityLevel());
	if (!OutEffectSpecHandle.IsValid())
	{
		return false;
	}
	
	AActor* CurrentAvatar = GetAvatarActorFromActorInfo();
	OutEffectSpecHandle.Data.Get()->GetContext().AddInstigator(CurrentAvatar, RangedWeapon);
	OutEffectSpecHandle.Data.Get()->GetContext().SetAbility(this);
	OutEffectSpecHandle.Data.Get()->GetContext().AddSourceObject(FirearmComponent);
	
	return true;
}

void UNinjaCombatFirearmAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	FindAndCacheRangedWeapon(TriggerEventData);
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
}

void UNinjaCombatFirearmAbility::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	RangedWeapon = nullptr;
	FirearmComponent = nullptr;
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}
