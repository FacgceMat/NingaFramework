// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatViewModel.h"
#include "UI/Interfaces/CombatViewModelInterface.h"
#include "ViewModel_TargetLock.generated.h"

/**
 * Identifies a target lock on the widget's combat owner.
 * 
 * The Combat Owner is usually set by the owning widget or a Widget Component, and it's used
 * by this ViewModel to evaluate the current Target Lock state, provided by the players Target
 * Manager Component.
 */
UCLASS(BlueprintType, Blueprintable, DisplayName = "Target Lock ViewModel")
class NINJACOMBATUI_API UViewModel_TargetLock : public UNinjaCombatViewModel, public ICombatViewModelInterface
{
	
	GENERATED_BODY()

public:

	// -- Begin Combat View Model Implementation
	virtual void SetWidgetOwner_Implementation(APlayerController* NewWidgetOwner) override;
	virtual void ClearWidgetOwner_Implementation() override;
	virtual void Reset() override;
	// -- End Combat View Model Implementation

	/**
	 * Provides player controller that owns this ViewModel.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|ViewModels|Target Lock")
	APlayerController* GetOwningPlayerController() const;
	
	/**
	 * Informs if the current target is locked by the owning player.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "NBS|Combat|ViewModels|Target Lock")
	bool IsLockedByPlayer() const { return bIsLockedByPlayer; }

protected:

	/** Indicates if the combatant is target locked by the HUD/Widget owner. */
	bool bIsLockedByPlayer = false;

	/** 
	 * Reacts to a change in the locked target, from the Target Lock Component.
	 */
	UFUNCTION()
	void HandleTargetChanged(UActorComponent* TargetManager, const AActor* NewCombatTarget, const AActor* OldCombatTarget);

	/** 
	 * Evaluates the new combat target, based on the combatant assigned to the widget.
	 * Broadcasts the lock state, if different from the current value.
	 */
	void UpdateTargetLockStateAndBroadcast(const AActor* NewCombatTarget);
	
private:

	TWeakObjectPtr<APlayerController> OwningPlayerControllerPtr;
	
};
