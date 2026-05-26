// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Types/FCombatFirearmAimIntent.h"
#include "UObject/Object.h"
#include "CombatAimIntentProviderInterface.generated.h"

class UNinjaCombatFirearmComponent;

UINTERFACE(MinimalAPI)
class UCombatAimIntentProviderInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Allows a Player Controller to provide data used for firearm aim fine-tuning.
 */
class NINJACOMBATFIREARM_API ICombatAimIntentProviderInterface
{
	GENERATED_BODY()

public:
	
	/**
	 * Provides the current aim intent for the given firearm.
	 * 
	 * @param Firearm			Component requesting the aim intent. You can use this for different intents per weapon.
	 * @param OutAimIntent		The aim intent to be used by the requested firearm component.
	 * @return					True if a valid aim intent was provided, false otherwise.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Aim Intent Provider")
	bool GetAimIntent(const UNinjaCombatFirearmComponent* Firearm, FCombatFirearmAimIntent& OutAimIntent) const;
	
};
