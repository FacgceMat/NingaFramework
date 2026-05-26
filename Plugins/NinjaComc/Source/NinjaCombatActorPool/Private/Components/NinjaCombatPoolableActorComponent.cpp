// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatPoolableActorComponent.h"

#include "NinjaCombatLog.h"
#include "TimerManager.h"
#include "Components/NinjaCombatActorPoolComponent.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"
#include "Runtime/Launch/Resources/Version.h"

UNinjaCombatPoolableActorComponent::UNinjaCombatPoolableActorComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(true);

	bIsMarkedForDeferredDestruction = false;
	PoolableActorState = EPoolableActorState::Inactive;
	TimeToLiveOutsidePool = 3.f;
	bApplyDefaultOwnerState = true;
}

void UNinjaCombatPoolableActorComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, PoolableActorState);
}

void UNinjaCombatPoolableActorComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	const UWorld* World = GetWorld();
	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(TimeToLiveHandle);
	}

	Super::EndPlay(EndPlayReason);
}

bool UNinjaCombatPoolableActorComponent::IsManagedByPool_Implementation() const
{
	return PoolManager.IsValid() && PoolManager->IsValidLowLevelFast();
}

bool UNinjaCombatPoolableActorComponent::ShouldUseStableNetworkingNames() const
{
	return Execute_IsManagedByPool(this);
}

bool UNinjaCombatPoolableActorComponent::IsOwnerManagedByPool() const
{
	return ShouldUseStableNetworkingNames();
}

void UNinjaCombatPoolableActorComponent::Reserve_Implementation()
{
	const AActor* Owner = GetOwningActor();
	if (IsValid(Owner) && Owner->HasAuthority() && !Execute_IsReserved(this) && !Execute_IsActive(this))
	{
		const EPoolableActorState PreviousState = PoolableActorState;
		PoolableActorState = EPoolableActorState::Reserved;
		OnRep_PoolableActorState(PreviousState);
	}
}

void UNinjaCombatPoolableActorComponent::Activate_Implementation()
{
	const AActor* Owner = GetOwningActor();
	if (IsValid(Owner) && Owner->HasAuthority() && !Execute_IsActive(this))
	{
		const EPoolableActorState PreviousState = PoolableActorState;
		PoolableActorState = EPoolableActorState::Active;
		OnRep_PoolableActorState(PreviousState);
	}
}

void UNinjaCombatPoolableActorComponent::Deactivate_Implementation()
{
	AActor* Owner = GetOwningActor();
	if (!IsValid(Owner) || !Owner->HasAuthority())
	{
		return;
	}

	// If this actor is not managed by the pool, then destroy it.
	// Otherwise, follow the expected state replication flow.
	//
	if (!Execute_IsManagedByPool(this) && !bIsMarkedForDeferredDestruction)
	{
		Owner->Destroy();
	}
	else if (Execute_IsReserved(this) || Execute_IsActive(this))
	{
		const EPoolableActorState PreviousState = PoolableActorState;
		PoolableActorState = EPoolableActorState::Inactive;
		OnRep_PoolableActorState(PreviousState);
	}
}

void UNinjaCombatPoolableActorComponent::InitializedByPool_Implementation(UNinjaCombatActorPoolComponent* InPool)
{
	UE_LOG(LogNinjaCombatActorPool, Log, TEXT("Actor %s managed by pool %s."), *GetNameSafe(GetOwner()), *GetNameSafe(InPool));
	PoolManager = InPool;
}

void UNinjaCombatPoolableActorComponent::NotifyPoolDestroyed_Implementation()
{
	AActor* Owner = GetOwningActor();
	if (!IsValid(Owner))
	{
		return;
	}

	// If the actor is currently active, mark it for destruction once it deactivates.
	// Otherwise, we can destroy the actor right away, since the pool has been emptied.
	//
	if (Execute_IsActive(this))
	{
		UE_LOG(LogNinjaCombatActorPool, Log, TEXT("Pool destroyed. Marking active actor %s for deferred destruction..."), *GetNameSafe(Owner));
		bIsMarkedForDeferredDestruction = true;
	}
	else
	{
		UE_LOG(LogNinjaCombatActorPool, Log, TEXT("Pool destroyed. Destroying actor %s."), *GetNameSafe(Owner));
		Owner->Destroy();
	}
}

void UNinjaCombatPoolableActorComponent::SetApplyDefaultOwnerState(const bool bInApplyDefaultOwnerState)
{
	bApplyDefaultOwnerState = bInApplyDefaultOwnerState;
}

void UNinjaCombatPoolableActorComponent::OnActivation_Implementation()
{
	if (bApplyDefaultOwnerState)
	{
		ApplyDefaultActivationState();
	}
	
	OnPoolableActorActivated.Broadcast(EPoolableActorState::Reserved, EPoolableActorState::Active);
}

void UNinjaCombatPoolableActorComponent::OnDeactivation_Implementation()
{
	if (bApplyDefaultOwnerState)
	{
		ApplyDefaultDeactivationState();
	}
	
	OnPoolableActorDeactivated.Broadcast(EPoolableActorState::Active, EPoolableActorState::Inactive);

	AActor* Owner = GetOwningActor();
	if (bIsMarkedForDeferredDestruction && IsValid(Owner))
	{
		UE_LOG(LogNinjaCombatActorPool, Log, TEXT("Destroying actor %s after waiting for its deactivation."), *GetNameSafe(Owner));
		Owner->Destroy();
	}
}

void UNinjaCombatPoolableActorComponent::HandleTimerExpired()
{
	UE_LOG(LogNinjaCombatActorPool, Verbose, TEXT("Timer to live outside the pool has expired. Deactivating actor %s."), *GetNameSafe(GetOwner()));
	Execute_Deactivate(this);
}

void UNinjaCombatPoolableActorComponent::OnRep_PoolableActorState(const EPoolableActorState PreviousActorState)
{
	// Check if the previous state was any "non-inactive" ones. This helps to evaluate if this
	// actor is being deactivated, or it's just the first replication of the "inactive" value.
	//
	const bool bWasActiveOrReserved = PreviousActorState == EPoolableActorState::Reserved || PreviousActorState == EPoolableActorState::Active;

	if (Execute_IsInactive(this) && bWasActiveOrReserved)
	{
		// Clear the timer to ensure we won't change the state again, by accident, even though
		// there are other locks to avoid that, in the actual deactivate method.
		//
		// Then, proceed with the deactivation logic in all clients.
		//
		const UWorld* World = GetWorld();
		if (IsValid(World))
		{
			World->GetTimerManager().ClearTimer(TimeToLiveHandle);
		}

		OnDeactivation();
	}
	else if (Execute_IsReserved(this))
	{
		// Make sure that reserved actors will return to the pool if they are not activated or
		// deliberately returned. This timer should be refreshed when they are actually in use.
		//
		StartTimerToReturnToPool();
	}
	else if (Execute_IsActive(this))
	{
		// Set or refresh the timer, in case it was already set from the "reserved" state.
		// Then proceed with the actual activation logic in all clients.
		//
		StartTimerToReturnToPool();
		OnActivation();
	}
}

void UNinjaCombatPoolableActorComponent::StartTimerToReturnToPool()
{
	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (TimeToLiveOutsidePool <= 0.f)
	{
		World->GetTimerManager().ClearTimer(TimeToLiveHandle);
		return;
	}

	const FTimerDelegate Delegate = FTimerDelegate::CreateUObject(this, &ThisClass::HandleTimerExpired);
	World->GetTimerManager().SetTimer(TimeToLiveHandle, Delegate, TimeToLiveOutsidePool, false);
}

void UNinjaCombatPoolableActorComponent::ApplyDefaultActivationState()
{
	AActor* Owner = GetOwningActor();
	if (!IsValid(Owner))
	{
		return;
	}

	const UWorld* World = Owner->GetWorld();
	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(TimeToLiveHandle);
	}

	Owner->SetActorEnableCollision(true);
	Owner->SetActorHiddenInGame(false);

	const bool bShouldTick = Owner->PrimaryActorTick.bStartWithTickEnabled;
	Owner->SetActorTickEnabled(bShouldTick);
}

void UNinjaCombatPoolableActorComponent::ApplyDefaultDeactivationState()
{
	AActor* Owner = GetOwningActor();
	if (!IsValid(Owner))
	{
		return;
	}

	const UWorld* World = Owner->GetWorld();
	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(TimeToLiveHandle);
	}

	Owner->SetActorEnableCollision(false);
	Owner->SetActorHiddenInGame(true);
	Owner->SetActorTickEnabled(false);
}

AActor* UNinjaCombatPoolableActorComponent::GetOwningActor() const
{
	return GetOwner();
}
