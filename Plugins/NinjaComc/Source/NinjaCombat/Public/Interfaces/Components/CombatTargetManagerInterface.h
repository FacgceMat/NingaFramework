// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatDelegates.h"
#include "UObject/Interface.h"
#include "CombatTargetManagerInterface.generated.h"

class ANinjaCombatMarkerActor;
class AGameplayAbilityTargetActor;

UINTERFACE(MinimalAPI)
class UCombatTargetManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that stores combat targets.
 */
class NINJACOMBAT_API ICombatTargetManagerInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Binds to a Multicast Delegate that will notify about changes in the combat target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	void BindToCombatTargetChangedDelegate(const FCombatTargetChangedDelegate& Delegate);

	/**
	 * Unbinds an object from the Target Changed delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	void UnbindFromTargetChangedDelegate(const UObject* Source);

	/**
	 * Checks if the manager has a Combat Target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	bool HasCombatTarget() const;
	virtual bool HasCombatTarget_Implementation() const;
	
	/**
	 * Provides a Combat Target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	AActor* GetCombatTarget() const;

	/**
	 * Stores a Combat Target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	void SetCombatTarget(AActor* NewCombatTarget);

	/**
	 * Provides the Ability Target Actor currently being used.
	 * Most likely created by a Cast Ability and its Ability Task.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	AGameplayAbilityTargetActor* GetAbilityTargetActor() const;

	/**
	 * Sets the Ability Target Actor currently being used.
	 * Most likely created by a Cast Ability and its Ability Task.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	void SetAbilityTargetActor(AGameplayAbilityTargetActor* NewAbilityTargetActor);
	
	/**
	 * Notifies this component that the owner is being targeted by a given source.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	void ReceiveTargetingSource(AActor* TargetingSource);
	virtual void ReceiveTargetingSource_Implementation(AActor* TargetingSource) { }

	/**
	 * Notifies this component that the owner is not being targeted by a source anymore. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	void ClearTargetingSource(AActor* TargetingSource);
	virtual void ClearTargetingSource_Implementation(AActor* TargetingSource) { }

	/**
	 * Provides the Target Lock actor used by this component, if any.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Target Manager")
	ANinjaCombatMarkerActor* GetTargetLockActor() const;
	
};

