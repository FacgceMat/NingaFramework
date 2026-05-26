// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AnimNotifyState_MeleeScan.h"
#include "GameplayEffect.h"
#include "AnimNotifyState_ParryScan.generated.h"

class UAnimSequenceBase;
class UMeshComponent;
class USkeletalMeshComponent;

/**
 * A specialized version of the melee scan that works like a parry scan.
 *
 * It will check for an active parry modifier in the weapon or owner, in case you want
 * to handle cases where different attributes can modify the size of a parry window.
 *
 * The parry modifier window is provided via the ParryScanWindowModifier, implemented
 * by the owner or weapon defined as the scan source.
 */
UCLASS(meta = (DisplayName = "Parry Scan"))
class NINJACOMBAT_API UAnimNotifyState_ParryScan : public UAnimNotifyState_MeleeScan
{
	
	GENERATED_BODY()

public:

	UAnimNotifyState_ParryScan();

	// -- Begin Anim Notify State implementation
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;
	virtual FString GetNotifyName_Implementation() const override;
	// -- End Anim Notify State implementation

protected:

	virtual bool CanExecuteScan() override;
	
	/**
	 * The gameplay tag that identifies this parry window.
	 * 
	 * Multiple parry windows can be used in the same attack, and they are considered
	 * active or not via the ParryScanWindowModifier interface.
	 *
	 * This is useful if you have in-game modifiers that make a parry window more lenient,
	 * so you might need more than one anim notify state.
	 *
	 * If this is gameplay tag is left empty, no check will be done using the interface,
	 * and this parry window is always considered active. 
	 */
	UPROPERTY(EditAnywhere, Category = "Parry Scan", meta = (categories="Combat.Parry.Window"))
	FGameplayTag ParryWindowTag;
	
};
