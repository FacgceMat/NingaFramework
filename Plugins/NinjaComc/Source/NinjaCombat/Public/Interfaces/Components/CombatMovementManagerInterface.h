// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "CombatMovementManagerInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatMovementManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that manages movement.
 */
class NINJACOMBAT_API ICombatMovementManagerInterface
{
	
	GENERATED_BODY()

public:

	/** 
	 * Handles a change in the current Knocked Down state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	void HandleKnockedDownStateChanged(UActorComponent* DamageManager, bool bNewIsKnockedDown);
	
	/**
	 * Handles a change in the current Blocking state.
	 *
	 * By default, a character will "walk" while blocking, instead of moving in a "jogging" speed.
	 * This behavior and the actual walking speed can be configured in the component's settings.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	void HandleBlockingStateChanged(UActorComponent* DefenseManager, bool bNewIsBlocking);
	
	/**
	 * Informs if the movement manager is currently in a knocked down state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	bool IsKnockedDown() const;
	
	/**
	 * Allows directly setting the knocked down state, regardless of Gameplay Events.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	void SetKnockedDown(bool bNewIsKnockedDown);
	
	/**
	 * Informs if the movement manager is currently in a blocking state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	bool IsBlocking() const;
	
	/**
	 * Allows directly setting the blocking state, regardless of Gameplay Events.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	void SetBlocking(bool bNewIsBlocking);

	/**
	 * Informs if the movement manager is currently in a strafing state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	bool IsStrafing() const;
	
	/**
	 * Allows directly setting the strafing state, regardless of Gameplay Events.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Movement Manager")
	void SetStrafing(bool bNewIsStrafing);
	
};

