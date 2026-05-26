// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Animation/NinjaCombatAnimNotify.h"
#include "AnimNotify_ReloadAmmo.generated.h"

/**
 * Sends a Gameplay Event to reload ammo.
 */
UCLASS(meta = (DisplayName = "Reload Ammo"))
class NINJACOMBATFIREARM_API UAnimNotify_ReloadAmmo : public UNinjaCombatAnimNotify
{
	
	GENERATED_BODY()
	
public:
	
	UAnimNotify_ReloadAmmo();

	// -- Begin Anim Notify implementation
	virtual void OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context) override;
	virtual FString GetNotifyName_Implementation() const override;
	// -- end Anim Notify implementation
	
};
