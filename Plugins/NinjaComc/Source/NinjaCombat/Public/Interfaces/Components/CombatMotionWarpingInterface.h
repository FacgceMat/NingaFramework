// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Runtime/Launch/Resources/Version.h"
#include "UObject/Interface.h"

#if ENGINE_MINOR_VERSION < 5
#include "InstancedStruct.h"
#else
#include "StructUtils/InstancedStruct.h"
#endif

#include "CombatMotionWarpingInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatMotionWarpingInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that handles Motion Warping.
 */
class NINJACOMBAT_API ICombatMotionWarpingInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Sets the provided Warp Target actor to the Warp Name.
	 *
	 * @param WarpName
	 *		Key used to store the warp target information.
	 *
	 * @param WarpContext
	 *		Context that will be used to calculate the Warp Target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Motion Warping")
	void SetCombatWarpTarget(const FName WarpName, UPARAM(meta = (BaseStruct = "/Script/NinjaCombat.CombatWarpContext")) FInstancedStruct WarpContext);

	/**
	 * Stops tracking the combat warp target, for the given warp name.
	 *
	 * @param WarpName
	 *		Name of the warp that has been previously defined.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Motion Warping")
	void StopTrackingWarpTarget(const FName WarpName);
	
	/**
	 * Clears the combat warp target.
	 * 
	 * @param WarpName
	 *		Name of the warp that has been previously defined.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Motion Warping")
	void ClearCombatWarpTarget(const FName WarpName);

};
