// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Providers/Animation/AnimationProvider_Reload.h"

#include "Components/NinjaCombatFirearmComponent.h"

UAnimationProvider_Reload::UAnimationProvider_Reload()
{
	DefaultSectionName = TEXT("Reload");
}

UAnimMontage* UAnimationProvider_Reload::GetMontageToPlay_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	UAnimMontage* AnimMontage = GetAbilityAnimationMontage(CombatAbility);
	if (AnimMontage != nullptr)
	{
		// The ability is overriding the value.
		return AnimMontage;
	}
	
	const UNinjaCombatFirearmComponent* FirearmComponent = GetFirearmComponent(CombatAbility);
	return IsValid(FirearmComponent) ? FirearmComponent->GetReloadMontage(): nullptr; 
}