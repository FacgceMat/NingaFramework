// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "FGameplayAbilityTargetData_ShotHit.generated.h"

/** 
 * Dedicated Target Data that handles shots and their indexes. 
 * Somewhat similar to how Lyra tracks these as well. 
 */
USTRUCT()
struct NINJACOMBATFIREARM_API FGameplayAbilityTargetData_ShotHit : public FGameplayAbilityTargetData_SingleTargetHit
{
	
	GENERATED_BODY()

	UPROPERTY()
	int32 ShotIndex = INDEX_NONE;
	
	UPROPERTY()
	bool bNearBlast = false;
	
};
