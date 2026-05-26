// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Types/FCombatFirearmAimIntent.h"
#include "UObject/Object.h"
#include "NinjaCombatAimAssist.generated.h"

class UNinjaCombatFirearmComponent;

/**
 * Base implementation for an aim assist that can further modify the aiming calculation.
 */
UCLASS(Abstract, Const, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced)
class NINJACOMBATFIREARM_API UNinjaCombatAimAssist : public UObject
{
	
	GENERATED_BODY()

public:
	
	/**
	 * Resolves optional aim assist and returns a biased aim direction.
	 *
	 * @param Avatar				The actor performing the aim.
	 * @param Firearm				The firearm requesting aim assist.
	 * @param AimIntent				The raw player-authored aim intent.
	 * @param AimOrigin				World-space origin of the shot.
	 * @param RawAimDirection		Raw already-normalized aim direction.
	 * @param ModifiedAimDirection	Modified aim direction.
	 * @return						Final aim direction (either raw or biased).
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Aim Assist")
	bool ResolveAimAssist(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, const FCombatFirearmAimIntent& AimIntent,
		const FVector& AimOrigin, const FVector& RawAimDirection, FVector& ModifiedAimDirection) const;
	
};
