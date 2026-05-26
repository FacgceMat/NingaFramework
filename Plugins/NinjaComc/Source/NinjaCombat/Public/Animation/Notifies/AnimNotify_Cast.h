// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Animation/NinjaCombatAnimNotify.h"
#include "AnimNotify_Cast.generated.h"

/**
 * Sends a Gameplay Event to perform cast a spell (buffs, debuffs, AoE, etc.)
 */
UCLASS(meta = (DisplayName = "Cast Spell"))
class NINJACOMBAT_API UAnimNotify_Cast : public UNinjaCombatAnimNotify
{
	
	GENERATED_BODY()

public:

	UAnimNotify_Cast();

	// -- Begin Anim Notify implementation
	virtual void OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context) override;
	virtual FString GetNotifyName_Implementation() const override;
	// -- end Anim Notify implementation	
	
};
