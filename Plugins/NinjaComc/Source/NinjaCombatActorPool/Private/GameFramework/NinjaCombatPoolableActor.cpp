// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatPoolableActor.h"

#include "Components/NinjaCombatPoolableActorComponent.h"
#include "Runtime/Launch/Resources/Version.h"

ANinjaCombatPoolableActor::ANinjaCombatPoolableActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	bReplicates = false;

#if (ENGINE_MAJOR_VERSION == 4 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 5))
	MinNetUpdateFrequency = 11.f;
	NetUpdateFrequency = 33.f;
#else
	SetMinNetUpdateFrequency(11.f);
	SetNetUpdateFrequency(33.f);
#endif

	PoolableActorComponent = CreateDefaultSubobject<UNinjaCombatPoolableActorComponent>(TEXT("PoolableActorComponent"));
}

bool ANinjaCombatPoolableActor::IsNameStableForNetworking() const
{
	if (IsValid(PoolableActorComponent) && PoolableActorComponent->ShouldUseStableNetworkingNames())
	{
		return true;
	}

	return Super::IsNameStableForNetworking();
}

bool ANinjaCombatPoolableActor::IsFullNameStableForNetworking() const
{
	if (IsValid(PoolableActorComponent) && PoolableActorComponent->ShouldUseStableNetworkingNames())
	{
		return true;
	}

	return Super::IsFullNameStableForNetworking();
}

void ANinjaCombatPoolableActor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (IsValid(PoolableActorComponent))
	{
		PoolableActorComponent->OnPoolableActorActivated.RemoveDynamic(this, &ThisClass::HandleComponentActivated);
		PoolableActorComponent->OnPoolableActorDeactivated.RemoveDynamic(this, &ThisClass::HandleComponentDeactivated);
	}

	Super::EndPlay(EndPlayReason);
}

bool ANinjaCombatPoolableActor::IsManagedByPool_Implementation() const
{
	return IsValid(PoolableActorComponent)
		&& Execute_IsManagedByPool(PoolableActorComponent);
}

bool ANinjaCombatPoolableActor::IsInactive_Implementation() const
{
	return IsValid(PoolableActorComponent)
		&& Execute_IsInactive(PoolableActorComponent);
}

bool ANinjaCombatPoolableActor::IsReserved_Implementation() const
{
	return IsValid(PoolableActorComponent)
		&& Execute_IsReserved(PoolableActorComponent);
}

bool ANinjaCombatPoolableActor::IsActive_Implementation() const
{
	return IsValid(PoolableActorComponent)
		&& Execute_IsActive(PoolableActorComponent);
}

void ANinjaCombatPoolableActor::Reserve_Implementation()
{
	if (IsValid(PoolableActorComponent))
	{
		Execute_Reserve(PoolableActorComponent);
	}
}

void ANinjaCombatPoolableActor::Activate_Implementation()
{
	if (!IsValid(PoolableActorComponent))
	{
		return;
	}

	PoolableActorComponent->OnPoolableActorActivated.RemoveDynamic(this, &ThisClass::HandleComponentActivated);
	PoolableActorComponent->OnPoolableActorActivated.AddDynamic(this, &ThisClass::HandleComponentActivated);

	Execute_Activate(PoolableActorComponent);
}

void ANinjaCombatPoolableActor::Deactivate_Implementation()
{
	if (!IsValid(PoolableActorComponent))
	{
		return;
	}

	PoolableActorComponent->OnPoolableActorDeactivated.RemoveDynamic(this, &ThisClass::HandleComponentDeactivated);
	PoolableActorComponent->OnPoolableActorDeactivated.AddDynamic(this, &ThisClass::HandleComponentDeactivated);

	Execute_Deactivate(PoolableActorComponent);
}

void ANinjaCombatPoolableActor::InitializedByPool_Implementation(UNinjaCombatActorPoolComponent* InPool)
{
	if (IsValid(PoolableActorComponent))
	{
		Execute_InitializedByPool(PoolableActorComponent, InPool);
	}
}

void ANinjaCombatPoolableActor::NotifyPoolDestroyed_Implementation()
{
	if (IsValid(PoolableActorComponent))
	{
		Execute_NotifyPoolDestroyed(PoolableActorComponent);
	}
}

UNinjaCombatPoolableActorComponent* ANinjaCombatPoolableActor::GetPoolableActorComponent() const
{
	return PoolableActorComponent;
}

void ANinjaCombatPoolableActor::HandleComponentActivated(EPoolableActorState PreviousState, EPoolableActorState NewState)
{
	OnActivation();
}

void ANinjaCombatPoolableActor::HandleComponentDeactivated(EPoolableActorState PreviousState, EPoolableActorState NewState)
{
	OnDeactivation();
}