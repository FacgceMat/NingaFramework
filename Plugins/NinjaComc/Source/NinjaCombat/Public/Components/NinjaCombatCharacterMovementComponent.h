// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Interfaces/Components/CombatMovementManagerInterface.h"
#include "NinjaCombatCharacterMovementComponent.generated.h"

UCLASS(ClassGroup=(NinjaCombat), meta=(BlueprintSpawnableComponent))
class NINJACOMBAT_API UNinjaCombatCharacterMovementComponent : public UCharacterMovementComponent, public ICombatMovementManagerInterface
{
	
	GENERATED_BODY()

public:

	UNinjaCombatCharacterMovementComponent(const FObjectInitializer& ObjectInitializer);

	// -- Begin Actor Component implementation
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void OnUnregister() override;
	// -- End Actor Component implementation

	// -- Begin Combat Movement Interface
	virtual void HandleKnockedDownStateChanged_Implementation(UActorComponent* DamageManager, bool bNewIsKnockedDown) override;
	virtual void HandleBlockingStateChanged_Implementation(UActorComponent* DefenseManager, bool bNewIsBlocking) override;
	virtual void SetKnockedDown_Implementation(bool bNewIsKnockedDown) override;
	virtual void SetBlocking_Implementation(bool bNewIsBlocking) override;
	virtual void SetStrafing_Implementation(bool bNewIsStrafing) override;
	virtual bool IsKnockedDown_Implementation() const override { return bIsKnockedDown; }
	virtual bool IsBlocking_Implementation() const override { return bIsBlocking; }
	virtual bool IsStrafing_Implementation() const override { return bIsStrafing; }
	// -- End Combat Movement Interface

	/**
	 * Sets the new max speed and creates the correct backup for movement modes.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Character Movement")
	virtual void SetMaxWalkSpeed(float NewMaxSpeed);

	/**
	 * Sets the strafing walk speed from an external source.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Character Movement")
	virtual void SetStrafingWalkSpeed(float NewMaxSpeed);

	/**
	 * Sets the blocking walk speed from an external source.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Character Movement")
	virtual void SetBlockingWalkSpeed(float NewMaxSpeed);
	
protected:
	
	/** Indicates if the character should strafe while blocking. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Strafing")
	bool bStrafeWhileBlocking;
	
    /** Strafing walk speed, set to the Movement Component. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Strafing")
    float StrafingWalkSpeed;

    /** Strafing acceleration, set to the Movement Component. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Strafing")
    float StrafingAcceleration;

    /** Strafing deceleration, set to the Movement Component. */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Strafing")
    float StrafingDeceleration;
    
	/**
	 * Defines if the owner will walk while blocking.
	 *
	 * By default, this leads to a change in the owner's Character Movement Component's walk speed,
	 * walk acceleration and walk deceleration. All these values are restored to their original
	 * values when the block state stops.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Blocking")
	bool bWalkWhileBlocking;
	
	/** Blocking walk speed, set to the Movement Component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Blocking", meta = (EditCondition = "bWalkWhileBlocking"))
	float BlockingWalkSpeed;

	/** Blocking acceleration, set to the Movement Component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Blocking", meta = (EditCondition = "bWalkWhileBlocking"))
	float BlockingAcceleration;

	/** Blocking deceleration, set to the Movement Component. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Blocking", meta = (EditCondition = "bWalkWhileBlocking"))
	float BlockingDeceleration;

	/** Speed while knocked down. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Knocked Down")
	float KnockedDownSpeed;

	/**
	 * Binds to any relevant delegates in the Combat System.
	 */
	virtual void BindToCombatSystem();

	/**
	 * Unbinds from any relevant delegates in the Combat System.
	 */
	virtual void UnbindFromCombatSystem();

	/**
	 * Attempts to bind to the Combat Manager.
	 */
	virtual void TryBindToCombatManager();

	/**
	 * Attempts to bind to the Damage Manager.
	 */
	virtual void TryBindToDamageManager();

	/**
	 * Attempts to bind to the Defense Manager.
	 */
	virtual void TryBindToDefenseManager();

	/**
	 * Unbinds from the Combat Manager.
	 */
	virtual void UnbindFromCombatManager();

	/**
	 * Unbinds from the Damage Manager.
	 */
	virtual void UnbindFromDamageManager();

	/**
	 * Unbinds from the Defense Manager.
	 */
	virtual void UnbindFromDefenseManager();

	/**
	 * Checks whether all combat systems have been bound.
	 */
	virtual bool IsFullyBoundToCombatSystem() const;
	
	/**
	 * Opportunity to back up any values from the Owner Character Movement, as it's retrieved.
	 */
	virtual void BackupMovementValues();
	
	/**
	 * Provides the default walk speed, before any changes (like "blocking"). 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Character Movement")
	FORCEINLINE float GetDefaultWalkSpeed() const { return DefaultWalkSpeed; }

	/**
	 * Provides the default acceleration, before any changes (like "blocking"). 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Character Movement")
	FORCEINLINE float GetDefaultAcceleration() const { return DefaultAcceleration; }

	/**
	 * Provides the default deceleration, before any changes (like "blocking"). 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Character Movement")
	FORCEINLINE float GetDefaultDeceleration() const { return DefaultDeceleration; }
	
private:

	/** Internal flag to inform a blocking state. */
	bool bIsKnockedDown;
	
	/** Internal flag to inform a blocking state. */
	bool bIsBlocking;

	/** Internal flag to inform a strafing state. */
	bool bIsStrafing;

	/** Indicates if this component is already bound to the Combat Manager. */
	bool bBoundToCombatManager;

	/** Indicates if this component is already bound to the Damage Manager. */
	bool bBoundToDamageManager;

	/** Indicates if this component is already bound to the Defense Manager. */
	bool bBoundToDefenseManager;
	
	/** Original walk speed, before any changes. */
	float DefaultWalkSpeed;

	/** Original acceleration, before any changes. */
	float DefaultAcceleration;

	/** Original deceleration, before any changes. */
	float DefaultDeceleration;

	/** Delegate handle for the strafing state changed binding. */
	FDelegateHandle StrafingDelegateHandle;
	
};