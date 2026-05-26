// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Providers/Animation/AnimationProvider_EquipmentWeapon.h"

#include "Abilities/GameplayAbility.h"
#include "Interfaces/Animation/CombatAnimationMontageProviderInterface.h"
#include "Types/FCombatEquipmentFunctionLibrary.h"

UObject* UAnimationProvider_EquipmentWeapon::GetSourceObject(const UGameplayAbility* Ability) const
{
	UObject* SourceObject = Ability->GetSourceObject(Ability->GetCurrentAbilitySpecHandle(), Ability->GetCurrentActorInfo());
	if (IsValid(SourceObject) && SourceObject->Implements<UCombatAnimationMontageProviderInterface>())
	{
		// This object is already a good fit, so let's return it. This could be the case if:
		//
		// 1. The ability was actually granted by a weapon actor.
		// 2. The source object is a custom inventory object that might point to a fragment.
		// 3. We have any custom object that we don't know about! :)
		//
		return SourceObject;
	}
	
	AActor* EffectCauser = FCombatEquipmentFunctionLibrary::GetEffectCauserForAbility(Ability);
	if (IsValid(EffectCauser) && EffectCauser->Implements<UCombatAnimationMontageProviderInterface>())
	{
		// This is the actor to be considered the weapon, as per the Equipment definition.
		return EffectCauser;
	}
	
	return nullptr;
}
