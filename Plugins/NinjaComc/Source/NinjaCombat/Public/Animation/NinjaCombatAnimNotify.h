// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/Interfaces/CombatAnimationScheduledNotifyInterface.h"
#include "Animation/AnimNotifies/AnimNotify.h"
#include "NinjaCombatAnimNotify.generated.h"

/**
 * Base Notify that facilitates retrieving combat components.
 */
UCLASS(Abstract)
class NINJACOMBAT_API UNinjaCombatAnimNotify : public UAnimNotify, public ICombatAnimationScheduledNotifyInterface
{
	
	GENERATED_BODY()

public:

	UNinjaCombatAnimNotify();
	
	virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
	virtual bool AcknowledgeScheduledExecution_Implementation(const FCombatAnimationScheduleContext& Context) override;
	virtual void OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context) override;
	
protected:
	
	/** True if this notify is being driven by an external scheduler. */
	UPROPERTY(Transient)
	bool bIsExternallyScheduled = false;	
	
	/** The execution ID that booked this notify. */
	UPROPERTY(Transient)
	uint32 LastScheduledExecutionId = INDEX_NONE;
	
	/** Enables external animation scheduling for this notify. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Scheduling")
	bool bEnableExternalScheduling = false;	
	
	/** Executes the actual logic for this notify. */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Animation|Notify")
	void ExecuteNotify(const FCombatAnimationScheduleContext& Context) const;
	
#if WITH_EDITOR
public:
	
	virtual bool CanBePlaced(UAnimSequenceBase* Animation) const override;
	
#endif
};
