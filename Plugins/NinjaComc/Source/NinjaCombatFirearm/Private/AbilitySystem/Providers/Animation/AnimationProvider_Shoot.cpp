// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Providers/Animation/AnimationProvider_Shoot.h"

#include "Components/NinjaCombatFirearmComponent.h"

UAnimationProvider_Shoot::UAnimationProvider_Shoot()
{
	DefaultSectionName = TEXT("Shoot");
}

UAnimMontage* UAnimationProvider_Shoot::GetMontageToPlay_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	UAnimMontage* AnimMontage = GetAbilityAnimationMontage(CombatAbility);
	if (AnimMontage != nullptr)
	{
		// The ability is overriding the value.
		return AnimMontage;
	}
	
	const UNinjaCombatFirearmComponent* FirearmComponent = GetFirearmComponent(CombatAbility);
	return IsValid(FirearmComponent) ? FirearmComponent->GetFireMontage(): nullptr; 
}

float UAnimationProvider_Shoot::GetPlayRate_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	const float PlayRate = GetAbilityPlayRate(CombatAbility);
	if (PlayRate > 0.f)
	{
		return PlayRate;
	}
	
	const UNinjaCombatFirearmComponent* FirearmComponent = GetFirearmComponent(CombatAbility);
	if (IsValid(FirearmComponent))
	{
		const FName SectionName = GetSectionName(CombatAbility);
		return FirearmComponent->CalculateFireMontagePlayRate(SectionName);
	}
	
	return DefaultPlayRate;
}
