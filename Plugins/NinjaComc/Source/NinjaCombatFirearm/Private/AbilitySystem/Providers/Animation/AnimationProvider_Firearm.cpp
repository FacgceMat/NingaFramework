// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Providers/Animation/AnimationProvider_Firearm.h"

#include "AbilitySystem/NinjaCombatFirearmAbility.h"
#include "Components/NinjaCombatFirearmComponent.h"

UAnimationProvider_Firearm::UAnimationProvider_Firearm()
{
	DefaultAnimationMontage = nullptr;
	DefaultPlayRate = 1.f;
}

UNinjaCombatFirearmComponent* UAnimationProvider_Firearm::GetFirearmComponent(UNinjaCombatGameplayAbility* CombatAbility)
{
	const UNinjaCombatFirearmAbility* ShootAbility = Cast<UNinjaCombatFirearmAbility>(CombatAbility);
	if (IsValid(ShootAbility))
	{
		return ShootAbility->GetFirearmComponent();
	}
	return nullptr;
}

#if WITH_EDITOR
bool UAnimationProvider_Firearm::CanEditChange(const FProperty* InProperty) const
{
	const FString PropertyName = InProperty->GetName();
	if (GET_MEMBER_NAME_CHECKED(ThisClass, DefaultAnimationMontage) == PropertyName)
	{
		return false;	
	}
	
	if (GET_MEMBER_NAME_CHECKED(ThisClass, DefaultPlayRate) == PropertyName)
	{
		return false;
	}
	
	return Super::CanEditChange(InProperty);
}
#endif
