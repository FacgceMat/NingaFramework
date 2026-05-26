// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilityTask_FireWeapon.h"
#include "AbilityTask_FireHitScan.generated.h"

/**
 * Hit-scan implementation of the shoot task. 
 */
UCLASS()
class NINJACOMBATFIREARM_API UAbilityTask_FireHitScan : public UAbilityTask_FireWeapon
{
	
	GENERATED_BODY()

protected:
	
	virtual bool HandleShot(FFireRequestResult& InOutResult) override;
	
	void DebugShot(const UWorld* World, const FVector& StartLocation, const FFireRequestResult& Result) const;
	
};
