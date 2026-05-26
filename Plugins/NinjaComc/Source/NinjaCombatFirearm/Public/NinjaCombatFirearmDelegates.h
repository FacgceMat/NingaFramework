// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "GameplayTagContainer.h"
#include "NinjaCombatFirearmDelegates.generated.h"

DECLARE_DYNAMIC_DELEGATE_TwoParams(FAvailableAmmoChangedDelegate, FGameplayTagContainer, AmmoTags, int32, AmmoCount);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FAvailableAmmoChangedDelegateMCDelegate, FGameplayTagContainer, AmmoTags, int32, AmmoCount);

UCLASS(Abstract, Const, Hidden, NotBlueprintable)
class NINJACOMBATFIREARM_API UNinjaCombatFirearmDelegates : public UObject
{
	GENERATED_BODY()
};
