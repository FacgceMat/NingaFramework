// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "GameFramework/NinjaCombatAim.h"
#include "NinjaCombatAim_Camera.generated.h"

/**
 * Aims to the player's camera center.  
 */
UCLASS(meta = (DisplayName = "Camera Aiming"))
class NINJACOMBATFIREARM_API UNinjaCombatAim_Camera : public UNinjaCombatAim
{
	
	GENERATED_BODY()
	
protected:
	
	virtual bool ComputeAimFrame(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FVector& OutSource, FVector& OutDirection) const override;

};
