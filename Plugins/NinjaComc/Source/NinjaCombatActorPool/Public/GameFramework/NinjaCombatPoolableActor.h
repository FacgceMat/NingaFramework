// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interfaces/CombatPoolableActorInterface.h"
#include "Types/EPoolableActorState.h"
#include "NinjaCombatPoolableActor.generated.h"

class UNinjaCombatActorPoolComponent;
class UNinjaCombatPoolableActorComponent;

/**
 * Base class for actors that can be pooled.
 *
 * The Pool will require the implemented interface, Combat Poolable Actor, however, this class
 * provides actor-level extensibility while forwarding the shared pool lifecycle to the
 * Poolable Actor Component.
 */
UCLASS(Abstract)
class NINJACOMBATACTORPOOL_API ANinjaCombatPoolableActor : public AActor, public ICombatPoolableActorInterface
{
	GENERATED_BODY()

public:

	ANinjaCombatPoolableActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// -- Begin Actor implementation
	virtual bool IsNameStableForNetworking() const override;
	virtual bool IsFullNameStableForNetworking() const override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Actor implementation

	// -- Begin Poolable Actor Implementation
	virtual bool IsManagedByPool_Implementation() const override;
	virtual bool IsInactive_Implementation() const override;
	virtual bool IsReserved_Implementation() const final override;
	virtual bool IsActive_Implementation() const final override;
	virtual void Reserve_Implementation() override;
	virtual void Activate_Implementation() override;
	virtual void Deactivate_Implementation() override;
	virtual void InitializedByPool_Implementation(UNinjaCombatActorPoolComponent* InPool) override;
	virtual void NotifyPoolDestroyed_Implementation() override;
	// -- End Poolable Actor Implementation

	/** 
	 * Provides the poolable actor component associated with this actor.
	 */
	UFUNCTION(BLueprintPure, Category = "NBS|Combat|Poolable Actor")
	UNinjaCombatPoolableActorComponent* GetPoolableActorComponent() const;
	
protected:

	/**
	 * Reacts to this actor being activated.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Poolable Actor")
	void OnActivation();
	virtual void OnActivation_Implementation() { }

	/**
	 * Reacts to this actor being deactivated.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Poolable Actor")
	void OnDeactivation();
	virtual void OnDeactivation_Implementation() { }

	/**
	 * Shared pool lifecycle component.
	 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	TObjectPtr<UNinjaCombatPoolableActorComponent> PoolableActorComponent;

private:

	UFUNCTION()
	void HandleComponentActivated(EPoolableActorState PreviousState, EPoolableActorState NewState);

	UFUNCTION()
	void HandleComponentDeactivated(EPoolableActorState PreviousState, EPoolableActorState NewState);
	
};