// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatDelegates.h"
#include "Types/FDamageCalculation.h"
#include "UObject/Interface.h"
#include "CombatDefenseManagerInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatDefenseManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that manages defense mechanisms.
 */
class NINJACOMBAT_API ICombatDefenseManagerInterface
{
	
	GENERATED_BODY()

public:
	
	/**
	 * Binds to a Multicast Delegate that will notify about changes in the blocking state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	void BindToBlockingStateChangedDelegate(const FBlockingStateChangedDelegate& Delegate);

	/**
	 * Binds to a Multicast Delegate that will notify about changes in the invulnerability state.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	void BindToInvulnerabilityStateChangedDelegate(const FInvulnerabilityStateChangedDelegate& Delegate);

	/**
	 * Unbinds an object from the blocking delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	void UnbindFromBlockingStateChangedDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the invulnerability delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	void UnbindFromInvulnerabilityStateChangedDelegate(const UObject* Source);
	
	/**
	 * Checks if the owner is blocking.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	bool IsBlocking() const;

	/**
	 * Checks if the owner is invulnerable.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	bool IsInvulnerable() const;

	/**
	 * Defends incoming damage.
	 * 
	 * @param Input			Details about the incoming damage.
	 * @param Output		Results of the damage calculation, including the defense.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Defense Manager")
	void MitigateDamage(const FDamageCalculationInput& Input, FDamageCalculationOutput& Output);
	
};
