// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Interfaces/CombatAnimationScheduledNotifyInterface.h"
#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "NinjaCombatAnimNotifyState.generated.h"

class UAbilitySystemComponent;

/**
 * Base Notify State that facilitates retrieving combat components.
 */
UCLASS(Abstract)
class NINJACOMBAT_API UNinjaCombatAnimNotifyState : public UAnimNotifyState, public ICombatAnimationScheduledNotifyInterface
{
	
	GENERATED_BODY()

public:

	UNinjaCombatAnimNotifyState();

	// -- Begin Notify State implementation
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float FrameDeltaTime, const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	// -- End Notify State implementation	

	virtual bool AcknowledgeScheduledExecution_Implementation(const FCombatAnimationScheduleContext& Context) override;
	virtual void OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context) override;
	virtual void OnScheduledTick_Implementation(const FCombatAnimationScheduleContext& Context, float DeltaTime) override;
	virtual void OnScheduledEnd_Implementation(const FCombatAnimationScheduleContext& Context, bool bWasCancelled) override;
	
	/**
	 * Provides the ASC related to the Mesh's owner.
	 */
	static UAbilitySystemComponent* GetAbilitySystemComponent(const AActor* Owner);
	
protected:

	bool bExpired;
	float PlayRate;
	float ElapsedTime;
	float NotifyDuration;
	float EffectiveDuration;

	UPROPERTY(Transient)
	bool bIsExternallyScheduled = false;
	
	/** Enables external animation scheduling for this notify. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scheduling")
	bool bEnableExternalScheduling = false;	
	
	/**
	 * Calculates the actual play rate, considering the Ability System Component as well.
	 *
	 * Having the ASC is not required, and this will work fine without it. But if the ASC is present,
	 * we need to determine the Play Rate set to its Animation Instance, and not the one in the Animation.
	 * 
	 * @param Owner		Actor that owns the ability system component.
	 * @param Animation			Animation being played, provides a fallback play rate if there's no ASC.
	 */
	virtual float GetActualPlayRate(AActor* Owner, const UAnimSequenceBase* Animation) const;	

	/**
	 * Invoked when the notify time expires, either from tick or end.
	 */
	virtual void HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation);
	
#if WITH_EDITOR
public:
	
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
	
#endif	
};
