// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "GameplayCueNotify_FirearmHit.generated.h"

/**
 * Represents a hit by a hitscan that applied a gameplay effect.
 * It respects the impact data table provided by the Firearm Component in the context.
 */
UCLASS(Abstract)
class NINJACOMBATFIREARM_API UGameplayCueNotify_FirearmHit : public UGameplayCueNotify_Static
{
	
	GENERATED_BODY()
	
public:
	
	UGameplayCueNotify_FirearmHit();
	
	// -- Begin Gameplay Cue Notify implementation
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
	// -- End Gameplay Cue Notify implementation
	
protected:
	
	/** Scale applied to the regular VFX, when we have a near blast hit, but no dedicated VFX. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm Hit")
	FVector NearBlastScaleForBaseParticles;
	
	static bool IsNearBlast(const FGameplayEffectContextHandle& ContextHandle);
	
};
