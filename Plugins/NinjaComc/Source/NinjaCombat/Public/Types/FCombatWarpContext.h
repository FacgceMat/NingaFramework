// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "FCombatWarpContext.generated.h"

class UTargetingPreset;

/**
 * Context that should be considered when setting up a warp name.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FCombatWarpContext
{
	
	GENERATED_BODY()

	/** Informs if this context is ready to be used.*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Warp Context")
	bool bHandled = false;
	
	/** If set to true, informs that a target should be tracked for a duration. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Warp Context")
	bool bTrackTarget = false;
	
	/** If set to true, will track the target until deliberately released. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Warp Context")
	bool bTrackContinuously = false;
	
	/** Warp Target that should be used by the Motion Warping component. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Warp Context")
	TWeakObjectPtr<AActor> WarpTarget;
	
};

/**
 * Variation of the Warp Context that uses a Targeting Preset.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FCombatWarpContext_TargetingPreset : public FCombatWarpContext
{
	
	GENERATED_BODY()

	/** Targeting Preset used to collect targets. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat Warp Context")
	TObjectPtr<UTargetingPreset> WarpTargetingPreset;
	
};