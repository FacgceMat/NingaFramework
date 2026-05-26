// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "ECombatReloadTrigger.generated.h"

UENUM(BlueprintType)
enum class ECombatReloadTrigger : uint8
{
	/** Ammo is fully granted when the ability starts. */
	AbilityStarts,

	/** Ammo is always granted from a Gameplay Event. */
	GameplayEvent
};
