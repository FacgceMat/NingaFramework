// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UObject/Interface.h"
#include "CombatIgnoredProjectileTargetsInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatIgnoredProjectileTargetsInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Allows the avatar to provide a list of actors that should be ignored by projectiles.
 * 
 * For example, if you have something like a warding area for players, where their projectiles
 * should go through, but enemy projectiles should be ignored. This list can be added to the 
 * player, maybe on collision, so it's added to internal ignored lists.
 * 
 * Keep in mind that actors **attached** to the player are ignored by default. 
 */
class NINJACOMBAT_API ICombatIgnoredProjectileTargetsInterface
{
	
	GENERATED_BODY()

public:

	/** 
	 * Provides a list of targets to ignore.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Ignored Projectile Targets")
	void GetIgnoredActorsForProjectile(TArray<AActor*>& ActorsToIgnore) const;
	
};
