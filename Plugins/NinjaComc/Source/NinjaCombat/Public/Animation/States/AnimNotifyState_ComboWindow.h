// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Animation/NinjaCombatAnimNotifyState.h"
#include "AnimNotifyState_ComboWindow.generated.h"

class UAnimSequenceBase;
class USkeletalMeshComponent;

/**
 * Opens a combo window, allowing follow-up attacks to be executed.
 */
UCLASS(meta = (DisplayName = "Combo Window"))
class NINJACOMBAT_API UAnimNotifyState_ComboWindow : public UNinjaCombatAnimNotifyState
{
	
	GENERATED_BODY()

public:

	UAnimNotifyState_ComboWindow();

	// -- Begin Anim Notify State implementation
	virtual void OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context) override;
	virtual void OnScheduledEnd_Implementation(const FCombatAnimationScheduleContext& Context, bool bWasCancelled) override;
	virtual FString GetNotifyName_Implementation() const override;
	// -- End Anim Notify State implementation
	
};
