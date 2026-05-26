// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Interfaces/CombatPoolableActorInterface.h"
#include "Types/EPoolableActorState.h"
#include "NinjaCombatPoolableActorComponent.generated.h"

class UNinjaCombatActorPoolComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FPoolableActorStateChangedSignature, EPoolableActorState, PreviousState, EPoolableActorState, NewState);

/**
 * Shared pool lifecycle component for actors that support the Combat Poolable Actor interface.
 */
UCLASS(ClassGroup=(Combat), Blueprintable, BlueprintType, meta=(BlueprintSpawnableComponent))
class NINJACOMBATACTORPOOL_API UNinjaCombatPoolableActorComponent : public UActorComponent, public ICombatPoolableActorInterface
{
	
	GENERATED_BODY()

public:

	UNinjaCombatPoolableActorComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// -- Begin UActorComponent implementation
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End UActorComponent implementation

	// -- Begin Combat Poolable Actor implementation
	virtual bool IsManagedByPool_Implementation() const override;
	virtual bool IsInactive_Implementation() const override { return PoolableActorState == EPoolableActorState::Inactive; }
	virtual bool IsReserved_Implementation() const final override { return PoolableActorState == EPoolableActorState::Reserved; }
	virtual bool IsActive_Implementation() const final override { return PoolableActorState == EPoolableActorState::Active; }
	virtual void Reserve_Implementation() override;
	virtual void Activate_Implementation() override;
	virtual void Deactivate_Implementation() override;
	virtual void InitializedByPool_Implementation(UNinjaCombatActorPoolComponent* InPool) override;
	virtual void NotifyPoolDestroyed_Implementation() override;
	// -- End Combat Poolable Actor implementation

	void SetApplyDefaultOwnerState(bool bInApplyDefaultOwnerState);
	
	/** Current replicated pool state. */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Poolable Actor")
	EPoolableActorState GetPoolableActorState() const { return PoolableActorState; }

	/** Returns true if the owner should advertise stable network names while managed by a pool. */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Poolable Actor")
	bool ShouldUseStableNetworkingNames() const;

	/** Default helper for forwarding actor IsNameStableForNetworking / IsFullNameStableForNetworking. */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Poolable Actor")
	bool IsOwnerManagedByPool() const;

	/** Event broadcast when the component transitions into the active state. */
	UPROPERTY(BlueprintAssignable, Category = "NBS|Combat|Components|Poolable Actor")
	FPoolableActorStateChangedSignature OnPoolableActorActivated;

	/** Event broadcast when the component transitions into the inactive state from reserved/active. */
	UPROPERTY(BlueprintAssignable, Category = "NBS|Combat|Components|Poolable Actor")
	FPoolableActorStateChangedSignature OnPoolableActorDeactivated;

protected:
	
	/**
	 * If true, the component applies the default owner activation/deactivation state.
	 * 
	 * By default, the activation state will manage: collision enabled, visible, ticking 
	 * restored on activation and the inverse on deactivation.
	 *
	 * Disable this if the owning actor wants full control over those transitions.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Poolable Actor")
	bool bApplyDefaultOwnerState;
	
	/** The time this actor can live outside the pool. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Poolable Actor")
	float TimeToLiveOutsidePool;

	/**
	 * Reacts to this actor being activated.
	 *
	 * The default implementation applies the same generic owner behavior shared by the existing
	 * poolable actors: enable collision, unhide, and restore ticking.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Poolable Actor")
	void OnActivation();
	virtual void OnActivation_Implementation();

	/**
	 * Reacts to this actor being deactivated.
	 *
	 * The default implementation disables collision, hides the owner, disables ticking, and
	 * destroys the owner if deferred destruction was requested.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Poolable Actor")
	void OnDeactivation();
	virtual void OnDeactivation_Implementation();

	/**
	 * Handles the owner once the timer has expired.
	 */
	UFUNCTION()
	virtual void HandleTimerExpired();

	/**
	 * Reacts to the replication of the Poolable Actor State property.
	 * Allows objects to perform certain tasks during different lifecycle states.
	 */
	UFUNCTION()
	virtual void OnRep_PoolableActorState(EPoolableActorState PreviousActorState);

	/**
	 * Starts the timer so an actor can be returned to the pool if nothing else forces it first.
	 *
	 * Usually, the timer starts when the actor is reserved, so it has to return at some point, and
	 * also (refreshed) when the actor is effectively out of the pool.
	 */
	virtual void StartTimerToReturnToPool();

	/** Applies the default generic activation reaction to the owner actor. */
	virtual void ApplyDefaultActivationState();

	/** Applies the default generic deactivation reaction to the owner actor. */
	virtual void ApplyDefaultDeactivationState();

	/** Returns the owner actor or null if unavailable. */
	AActor* GetOwningActor() const;

private:

	/** Pool that is managing this actor */
	TWeakObjectPtr<UNinjaCombatActorPoolComponent> PoolManager;

	/** The state of this actor in the pool. */
	UPROPERTY(ReplicatedUsing = OnRep_PoolableActorState)
	EPoolableActorState PoolableActorState;

	/** Informs when the pool has been deactivated. */
	UPROPERTY()
	uint8 bIsMarkedForDeferredDestruction:1;

	/** Handle to the Time To Live handle, tracking lifetime outside the pool. */
	FTimerHandle TimeToLiveHandle;
	
};