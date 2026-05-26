// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Providers/NinjaCombatAnimationProvider.h"
#include "AnimationProvider_Firearm.generated.h"

class UNinjaCombatFirearmComponent;

/**
 * Works in conjunction with the Shoot ability and the Firearm Component.
 */
UCLASS(Abstract, NotBlueprintable)
class NINJACOMBATFIREARM_API UAnimationProvider_Firearm : public UNinjaCombatAnimationProvider
{
	
	GENERATED_BODY()
	
public:

	UAnimationProvider_Firearm();
	
protected:
	
	/** 
	 * Provides the Firearm Component being used by the provided firearm ability.
	 */
	static UNinjaCombatFirearmComponent* GetFirearmComponent(UNinjaCombatGameplayAbility* CombatAbility);

#if WITH_EDITOR
	
	virtual bool CanEditChange(const FProperty* InProperty) const override;
	
#endif
};
