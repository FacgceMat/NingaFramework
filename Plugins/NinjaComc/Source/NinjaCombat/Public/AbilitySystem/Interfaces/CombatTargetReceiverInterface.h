// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatTargetReceiverInterface.generated.h"

class UNinjaCombatManagerComponent;

UINTERFACE(MinimalAPI)
class UCombatTargetReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines an object that can receive a combat target.
 */
class NINJACOMBAT_API ICombatTargetReceiverInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Receives the Combat Target from a source.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Actor Receiver")
	void ReceiveCombatTarget(AActor* CombatTarget);

	/**
	 * Receives the Combat Target from a source, with a recalculated location.
	 *
	 * @param CombatTarget		The target that will be used for the warp.
	 * @param BestLocation		An optional location that is used to override the warp target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Actor Receiver")
	void ReceiveCombatTargetWithBestLocation(AActor* CombatTarget, FVector BestLocation);
	
};