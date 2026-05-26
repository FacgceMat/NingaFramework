// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Providers/Animation/AnimationProvider_Weapon.h"

#include "AbilitySystem/NinjaCombatGameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "Interfaces/Animation/CombatAnimationMontageProviderInterface.h"
#include "Runtime/Launch/Resources/Version.h"

UAnimMontage* UAnimationProvider_Weapon::GetMontageToPlay_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	UAnimMontage* AnimMontage = GetAbilityAnimationMontage(CombatAbility);
	if (AnimMontage != nullptr)
	{
		// The ability is overriding the value.
		return AnimMontage;
	}
	
	const UObject* SourceObject = GetSourceObject(CombatAbility);
	if (!IsValid(SourceObject) || !SourceObject->Implements<UCombatAnimationMontageProviderInterface>())
	{
		// We don't have a valid source object, fallback to the default value.
		return DefaultAnimationMontage;
	}
	
	FGameplayTagContainer AbilityTags;
	GetAbilityTags(CombatAbility, AbilityTags);
	
	UAnimMontage* Montage = ICombatAnimationMontageProviderInterface::Execute_GetAnimationMontage(SourceObject, AbilityTags);
	if (!IsValid(Montage))
	{
		// The interface did not provide a montage, fallback to the default value.
		return DefaultAnimationMontage;
	}
	
	return Montage;
}

FName UAnimationProvider_Weapon::GetSectionName_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	const UObject* SourceObject = GetSourceObject(CombatAbility);
	if (!IsValid(SourceObject) || !SourceObject->Implements<UCombatAnimationMontageProviderInterface>())
	{
		// We don't have a valid source object, fallback to the default value.
		return DefaultSectionName;
	}
	
	FGameplayTagContainer AbilityTags;
	GetAbilityTags(CombatAbility, AbilityTags);
	
	const FName SectionName = ICombatAnimationMontageProviderInterface::Execute_GetSectionName(SourceObject, AbilityTags);
	return SectionName != NAME_None ? SectionName : DefaultSectionName;
}

float UAnimationProvider_Weapon::GetPlayRate_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	const UObject* SourceObject = GetSourceObject(CombatAbility);
	if (!IsValid(SourceObject) || !SourceObject->Implements<UCombatAnimationMontageProviderInterface>())
	{
		// We don't have a valid source object, fallback to the default value.
		return DefaultPlayRate;
	}
	
	FGameplayTagContainer AbilityTags;
	GetAbilityTags(CombatAbility, AbilityTags);
	
	const float PlayRate = ICombatAnimationMontageProviderInterface::Execute_GetPlayRate(SourceObject, AbilityTags);
	return PlayRate > 0.f ? PlayRate : DefaultPlayRate;
}

UObject* UAnimationProvider_Weapon::GetSourceObject(const UGameplayAbility* Ability) const
{
	if (!IsValid(Ability))
	{
		return nullptr;
	}
	
	UObject* SourceObject = Ability->GetSourceObject(Ability->GetCurrentAbilitySpecHandle(), Ability->GetCurrentActorInfo());
	if (IsValid(SourceObject) && SourceObject->Implements<UCombatAnimationMontageProviderInterface>())
	{
		return SourceObject;
	}
	
	return nullptr;
}

void UAnimationProvider_Weapon::GetAbilityTags(const UGameplayAbility* Ability, FGameplayTagContainer& Tags)
{
	if (!IsValid(Ability))
	{
		return;
	}
#if ENGINE_MAJOR_VERSION <= 5 && ENGINE_MINOR_VERSION < 5
	Tags.AppendTags(Ability->AbilityTags);
#else
	Tags.AppendTags(Ability->GetAssetTags());
#endif
}
