// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AnimationProvider_Firearm.h"
#include "AnimationProvider_Reload.generated.h"

/**
 * Works in conjunction with the Reload ability and the Firearm Component.
 * It will retrieve the reload animation from the firearm component.
 */
UCLASS(Blueprintable, meta = (DisplayName = "Firearm: Reload"))
class NINJACOMBATFIREARM_API UAnimationProvider_Reload : public UAnimationProvider_Firearm
{
	
	GENERATED_BODY()
	
public:
	
	UAnimationProvider_Reload();
	
	// -- Begin Animation Provider implementation
	virtual UAnimMontage* GetMontageToPlay_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const override;
	// -- End Animation Provider implementation
	
};
