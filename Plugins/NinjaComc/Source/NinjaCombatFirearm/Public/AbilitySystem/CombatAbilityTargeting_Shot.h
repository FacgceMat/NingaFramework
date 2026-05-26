// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayPrediction.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Types/FCombatFirearmTypes.h"
#include "UObject/Object.h"
#include "CombatAbilityTargeting_Shot.generated.h"

/**
 * A simple boundary that represents a single shot outcome, to be connected to the GAS targeting layer.
 */
UCLASS()
class NINJACOMBATFIREARM_API UCombatAbilityTargeting_Shot : public UObject
{
	
	GENERATED_BODY()
	
public:
	
	/**
	 * Context required to process a single shot through ASC.
	 * This struct intentionally contains only identity and prediction data.
	 */
	struct FWeaponFireContext
	{
		/** Sequential index of the shot within the firing session. */
		int32 ShotIndex = INDEX_NONE;

		/** Ability spec responsible for this shot. */
		FGameplayAbilitySpecHandle AbilitySpecHandle;

		/** Prediction key associated with the ability activation. */
		FPredictionKey PredictionKey;

		/** Whether this shot was produced by a locally controlled actor. */
		bool bIsLocallyControlled = false;

		/** Whether this execution is authoritative. */
		bool bIsAuthority = false;
	};	
	
	/**
	 * Executes ASC-compliant targeting for a **single** shot.
	 *
	 * @param Ability		The owning gameplay ability.
	 * @param Context		Shot-level identity and prediction context.
	 * @param Results		Results that must be filtered and used to generate valid data.
	 * @return				A fully populated target data handle representing this shot.
	 */
	static FGameplayAbilityTargetDataHandle Execute(const UGameplayAbility* Ability, const FWeaponFireContext& Context, const TArray<FFireRequestResult>& Results);
	
};
