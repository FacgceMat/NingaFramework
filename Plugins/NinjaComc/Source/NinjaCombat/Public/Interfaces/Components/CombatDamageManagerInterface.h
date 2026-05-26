// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatDelegates.h"
#include "Types/FDamageCalculation.h"
#include "Types/FDamageEntry.h"
#include "UObject/Interface.h"
#include "CombatDamageManagerInterface.generated.h"

class UNinjaCombatDamageDataAsset;
class UGameplayAbility;
class UGameplayEffect;

UINTERFACE(MinimalAPI)
class UCombatDamageManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that manages damage.
 */
class NINJACOMBAT_API ICombatDamageManagerInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Binds to a Multicast Delegate that will notify when the stagger state changes.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void BindToStaggerStateChangedDelegate(const FStaggeredStateChangedDelegate& Delegate);

	/**
	 * Binds to a Multicast Delegate that will notify about damage received.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void BindToDamageReceivedDelegate(const FDamageReceivedDelegate& Delegate);

	/**
	 * Binds to a Multicast Delegate that will notify if the owner is knocked down, entering a revive state.
	 * This is an optional intermediate state that can happen between zero damage and death.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void BindToKnockedDownStateChangedDelegate(const FKnockedDownStateChangedDelegate& Delegate);
	
	/**
	 * Binds to a Multicast Delegate that will notify about the owner's death.
	 * This is broadcast at the moment when the owner received fatal damage.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void BindToOwnerDiedDelegate(const FOwnerDiedDelegate& Delegate);

	/**
	 * Binds to a Multicast Delegate that will notify about the owner's death.
	 * This is broadcast when the owner has finished the death flow.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void BindToOwnerFinishedDyingDelegate(const FOwnerDiedDelegate& Delegate);
	
	/**
	 * Unbinds an object from the stagger state changed delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void UnbindFromStaggerStateChangedDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the damage received delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void UnbindFromDamageReceivedDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the knocked down delegate.
	 * This delegate triggers when a knocked down state starts.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void UnbindFromKnockedDownStateChangedDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the death delegate.
	 * This delegate triggers when a fatal hit is received.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void UnbindFromOwnerDiedDelegate(const UObject* Source);

	/**
	 * Unbinds an object from the death delegate.
	 * This delegate triggers when the death workflow ends.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void UnbindFromOwnerFinishedDyingDelegate(const UObject* Source);
	
	/**
	 * Provides the Damage Data Asset used by the Damage Manager. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	const UNinjaCombatDamageDataAsset* GetDamageData() const;
	
	/**
	 * Checks if the owner is staggered.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	bool IsStaggered() const;

	/** 
	 * Checks if the owner is knocked down.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	bool IsKnockedDown() const;
	
	/**
	 * Checks if the owner is dead.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	bool IsDead() const;
	
	/**
	 * Calculates incoming damage.
	 * 
	 * @param Input			Details about the incoming damage.
	 * @param Output		Results of the damage calculation.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void CalculateDamage(const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const;
	
	/**
	 * Receives damage that was received by this component's owner and must be handled.
	 *
	 * Usually called by the Attribute Set managing the incoming damage.
	 * 
	 * @param EffectSpec
	 *		Spec containing all the information regarding the effect that applied the damage.
	 *		It can be further expanded using the appropriate Effect Context proxy.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, BlueprintAuthorityOnly, Category = "NBS|Combat|Interfaces|Damage Manager")
	void RegisterDamageReceived(const FGameplayEffectSpec& EffectSpec);
	
	/**
	 * Handles damage that was received by this component's owner.
	 *
	 * Usually called by the Damage List, once a damage entry replicates.
	 * 
	 * @param DamageEntry
	 *		Details about the damage. Provides access to the time when it was received and
	 *		to the Gameplay Effect Spec that was originally used to generate the entry.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void HandleDamageReceived(const FDamageEntry& DamageEntry);

	/**
	 * Enables the Ragdoll physics on the character's mesh, usually during the death process.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void EnableRagdollPhysics();
	
	/** 
	 * Sets the knockback state internally if not set yet.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void EnterKnockDownState();	
	
	/** 
	 * Sets the death state internally if not set yet.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void EnterDeathState();
	
	/** 
	 * Starts the Death Event. This is where you would stop movement, interrupt abilities, etc.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void StartDying();

	/**
	 * Finishes the Death Event, handling things like un-possess and destroying actors.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Damage Manager")
	void FinishDying();
	
};
