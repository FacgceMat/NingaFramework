// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AnimationProvider_Firearm.h"
#include "AnimationProvider_Shoot.generated.h"

/**
 * Works in conjunction with the Shoot ability and the Firearm Component.
 * It will retrieve the shoot animation from the firearm component.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Firearm: Shoot"))
class NINJACOMBATFIREARM_API UAnimationProvider_Shoot : public UAnimationProvider_Firearm
{
	
	GENERATED_BODY()
	
public:
	
	UAnimationProvider_Shoot();
	
	// -- Begin Animation Provider implementation
	virtual UAnimMontage* GetMontageToPlay_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const override;
	virtual float GetPlayRate_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const override;
	// -- End Animation Provider implementation
	
};
