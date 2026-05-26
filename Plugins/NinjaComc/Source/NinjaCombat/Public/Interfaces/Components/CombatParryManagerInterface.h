// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatDelegates.h"
#include "UObject/Interface.h"
#include "CombatParryManagerInterface.generated.h"

UINTERFACE(MinimalAPI)
class UCombatParryManagerInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that manages parries.
 */
class NINJACOMBAT_API ICombatParryManagerInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Binds to a Multicast Delegate that will notify when the parry attacker window changes.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	void BindToParryAttackerWindowChangedDelegate(const FParryWindowChangedDelegate& Delegate);
	
	/**
	 * Binds to a Multicast Delegate that will notify when the parry victim window changes.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	void BindToParryVictimWindowChangedDelegate(const FParryWindowChangedDelegate& Delegate);

	/**
	 * Binds to a Multicast Delegate that will notify when the riposte window changes.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	void BindToRiposteWindowChangedDelegate(const FRiposteWindowChangedDelegate& Delegate);
	
	/**
	 * Unbinds an object from the parry attacker window changed delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	void UnbindFromParryAttackerWindowChangedDelegate(const UObject* Source);
	
	/**
	 * Unbinds an object from the parry victim window changed delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	void UnbindFromParryVictimWindowChangedDelegate(const UObject* Source);

	/**
	 * Unbinds an object from the riposte window changed delegate.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	void UnbindFromRiposteWindowChangedDelegate(const UObject* Source);
	
	/**
	 * Checks if the parry window is open as an attacker.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	bool InParryAttackerWindow() const;
	
	/**
	 * Checks if the parry window is open as a victim.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	bool InParryVictimWindow() const;

	/**
	 * Checks if the riposte window is open.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Parry Manager")
	bool InRiposteWindow() const;
	
};
