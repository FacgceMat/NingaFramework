// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayCueNotify_Static.h"
#include "GameplayCueNotify_FirearmTracer.generated.h"

class UNiagaraSystem;

/**
 * Represents a hitscan in the world using a Niagara Effect Tracer effect.
 * 
 * The source location is determined by the muzzle socket name. End location is provided
 * via the Gameplay Cue Parameter data (params.location).
 */
UCLASS(Abstract)
class NINJACOMBATFIREARM_API UGameplayCueNotify_FirearmTracer : public UGameplayCueNotify_Static
{
	
	GENERATED_BODY()
	
public:
	
	UGameplayCueNotify_FirearmTracer();
	
	// -- Begin Gameplay Cue Notify implementation
	virtual bool OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const override;
	// -- End Gameplay Cue Notify implementation

protected:

	/** Socket used to anchor the bullet trace. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm Tracer")
	FName MuzzleSocketName;
	
	/** Name of the Niagara parameter for the target location. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm Tracer")
	FName EndLocationParameterName;
	
	/** Niagara system for the cue. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm Tracer")
	TObjectPtr<UNiagaraSystem> Tracer;
	
	/** 
	 * Provides the Muzzle Location to be used as the tracer source.
	 */
	bool GetMuzzleLocation(const FGameplayCueParameters& Parameters, FTransform& OutLocation) const;
	
};
