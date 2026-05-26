// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NinjaCombatDelegates.h"
#include "Types/FCombatComboWindowRequest.h"
#include "UObject/Interface.h"
#include "CombatComboManagerInterface.generated.h"

class UInputAction;
class UStateTree;

UINTERFACE(MinimalAPI)
class UCombatComboManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that tracks combat combos.
 */
class NINJACOMBAT_API ICombatComboManagerInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Binds to a Multicast Delegate that will notify about the combo window state.
	 * 
	 * @param Delegate
	 *		Function to be notified about changes in the combo window state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void BindToComboWindowChangedDelegate(const FComboWindowChangedDelegate& Delegate);

	/**
	 * Binds to a Multicast Delegate that will notify about the count of targets hit.
	 * 
	 * @param Delegate
	 *		Function to be notified about changes in the target count.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void BindToTargetCountChangedDelegate(const FComboTargetCountChangedDelegate& Delegate);
	
	/**
	 * Binds to a Multicast Delegate that will notify about the combo count changes.
	 * 
	 * @param Delegate
	 *		Function to be notified about changes in the combo count.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void BindToComboCountChangedDelegate(const FComboCountChangedDelegate& Delegate);
	
	/**
	 * Binds to a Multicast Delegate that will notify about the end of a combo.
	 * 
	 * @param Delegate
	 *		Function to be notified about the end of a combo.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void BindToComboFinishedDelegate(const FComboFinishedDelegate& Delegate);

	/**
	 * Unbinds an object from the combo window state delegate.
	 * 
	 * @param Source
	 *		Source object that will be removed from the invocation list.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void UnbindFromComboWindowChangedDelegate(const UObject* Source);

	/**
	 * Unbinds an object from the combo target count delegate.
	 * 
	 * @param Source
	 *		Source object that will be removed from the invocation list.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void UnbindFromComboTargetCountDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the combo count delegate.
	 * 
	 * @param Source
	 *		Source object that will be removed from the invocation list.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void UnbindFromComboCountChangedDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the combo finished delegate.
	 * 
	 * @param Source
	 *		Source object that will be removed from the invocation list.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void UnbindFromComboFinishedDelegate(const UObject* Source);

	/**
	 * Informs if a state change already happened during a combo window.
	 *
	 * @return
	 *		True if a state was already changed, potentially blocking other changes.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	bool HasChangedStateDuringThisWindow() const;
	
	/**
	 * Checks if the character has the combo input window open.
	 *
	 * @return
	 *		True if the Combo Window is active. False otherwise.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	bool InComboWindow() const;

	/**
	 * Opens the combo window, allowing chained execution of attacks.
	 * 
	 * Receives a maximum duration for the window, which comes into effect if
	 * no external source calls "CloseComboWindow" before the duration expires.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void OpenComboWindow(const FCombatComboWindowRequest& Request);

	/**
	 * Closes the combo window.
	 */    
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void CloseComboWindow();

	/**
	 * Provides the current Combo Count.
	 *
	 * @return
	 *		The current count for the combo. Zero or greater.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	int32 GetComboCount() const;

	/**
	 * Allows deliberately setting the combo count to a number.
	 *
	 * @param NewComboCount
	 *		New count set to the combo. Must be zero or greater.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void SetComboCount(int32 NewComboCount);

	/**
	 * Provides the amount of targets hit by the current attack.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	int32 GetTargetCount() const;

	/**
	 * Registers a target hit during the current attack.
	 *
	 * @param Target
	 *		Actor that was hit.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void RegisterTargetFromCurrentAttack(const AActor* Target);

	/**
	 * Resets the target count.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void ResetTargetCount();
	
	/**
	 * Starts the combo with a given data asset.
	 *
	 * @param NewComboTree
	 *		New Combo State Tree to use for the combo.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void StartCombo(UStateTree* NewComboTree);

	/**
	 * Advances the combo, via a combo event tag
	 *
	 * @param ComboEventTag
	 *		Combo Event Tag, used to trigger the next ability.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void AdvanceCombo(FGameplayTag ComboEventTag);

	/**
	 * Resets the combo.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Combo Manager")
	void ResetCombo(bool bWasInterrupted);
	
};
