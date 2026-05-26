// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatCharacterMovementComponent.h"

#include "NinjaCombatDelegates.h"
#include "NinjaCombatFunctionLibrary.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"
#include "Interfaces/Components/CombatDefenseManagerInterface.h"

UNinjaCombatCharacterMovementComponent::UNinjaCombatCharacterMovementComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	
	bIsStrafing = false;
	bStrafeWhileBlocking = true;
	StrafingWalkSpeed = MaxWalkSpeed;
	StrafingAcceleration = MaxAcceleration;
	StrafingDeceleration = BrakingDecelerationWalking;
	
	bIsBlocking = false;
	bWalkWhileBlocking = true;
	BlockingWalkSpeed = 180.f;
	BlockingAcceleration = 1024.f;
	BlockingDeceleration = 1024.f;

	bIsKnockedDown = false;
	bBoundToCombatManager = false;
	bBoundToDamageManager = false;
	bBoundToDefenseManager = false;
	
	DefaultWalkSpeed = 0.f;
	DefaultAcceleration = 0.f;
	DefaultDeceleration = 0.f;
	
	KnockedDownSpeed = 30.f;
}

void UNinjaCombatCharacterMovementComponent::BeginPlay()
{
	Super::BeginPlay();

	BackupMovementValues();
	BindToCombatSystem();	
}

void UNinjaCombatCharacterMovementComponent::TickComponent(const float DeltaTime, const enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!IsFullyBoundToCombatSystem())
	{
		BindToCombatSystem();
	}
}

void UNinjaCombatCharacterMovementComponent::OnUnregister()
{
	UnbindFromCombatSystem();
	Super::OnUnregister();
}

void UNinjaCombatCharacterMovementComponent::BackupMovementValues()
{
	DefaultWalkSpeed = MaxWalkSpeed;
	DefaultAcceleration = MaxAcceleration;
	DefaultDeceleration = BrakingDecelerationWalking;
}

void UNinjaCombatCharacterMovementComponent::BindToCombatSystem()
{
	TryBindToCombatManager();
	TryBindToDamageManager();
	TryBindToDefenseManager();
}

void UNinjaCombatCharacterMovementComponent::UnbindFromCombatSystem()
{
	UnbindFromDamageManager();
	UnbindFromDefenseManager();
	UnbindFromCombatManager();
}

void UNinjaCombatCharacterMovementComponent::TryBindToCombatManager()
{
	if (bBoundToCombatManager)
	{
		return;
	}
	
	UNinjaCombatManagerComponent* CombatComponent = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(GetOwner());
	if (IsValid(CombatComponent))
	{
		StrafingDelegateHandle = CombatComponent->OnStrafingStateChanged.AddWeakLambda(this, [this](const bool bNewIsStrafing)
		{
			if (IsValid(this))
			{
				Execute_SetStrafing(this, bNewIsStrafing);
			}
		});

		const bool bIsAlreadyStrafing = CombatComponent->IsStrafing();
		Execute_SetStrafing(this, bIsAlreadyStrafing);
		
		bBoundToCombatManager = true;
	}
}

void UNinjaCombatCharacterMovementComponent::TryBindToDamageManager()
{
	if (bBoundToDamageManager)
	{
		return;
	}
	
	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(GetOwner());
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
	{
		FKnockedDownStateChangedDelegate KnockedDownDelegate;
		KnockedDownDelegate.BindDynamic(this, &ThisClass::HandleKnockedDownStateChanged);
		ICombatDamageManagerInterface::Execute_BindToKnockedDownStateChangedDelegate(DamageComponent, KnockedDownDelegate);
		bIsKnockedDown = ICombatDamageManagerInterface::Execute_IsKnockedDown(DamageComponent);

		bBoundToDamageManager = true;
	}
}

void UNinjaCombatCharacterMovementComponent::TryBindToDefenseManager()
{
	if (bBoundToDefenseManager)
	{
		return;
	}
	
	UActorComponent* DefenseComponent = UNinjaCombatFunctionLibrary::GetDefenseManagerComponent(GetOwner());
	if (UNinjaCombatFunctionLibrary::IsValidDefenseManagerComponent(DefenseComponent))
	{
		FBlockingStateChangedDelegate BlockingStateChangedDelegate;
		BlockingStateChangedDelegate.BindDynamic(this, &ThisClass::HandleBlockingStateChanged);
		ICombatDefenseManagerInterface::Execute_BindToBlockingStateChangedDelegate(DefenseComponent, BlockingStateChangedDelegate);

		const bool bIsAlreadyBlocking = ICombatDefenseManagerInterface::Execute_IsBlocking(DefenseComponent);
		Execute_SetBlocking(this, bIsAlreadyBlocking);

		if (bStrafeWhileBlocking && bIsAlreadyBlocking)
		{
			Execute_SetStrafing(this, true);
		}
		
		bBoundToDefenseManager = true;
	}
}

void UNinjaCombatCharacterMovementComponent::UnbindFromCombatManager()
{
	if (!bBoundToCombatManager)
	{
		return;
	}
	
	UNinjaCombatManagerComponent* CombatComponent = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(GetOwner());
	if (IsValid(CombatComponent))
	{
		if (StrafingDelegateHandle.IsValid())
		{
			CombatComponent->OnStrafingStateChanged.Remove(StrafingDelegateHandle);
		}
	}

	StrafingDelegateHandle.Reset();
	bBoundToCombatManager = false;
}

void UNinjaCombatCharacterMovementComponent::UnbindFromDamageManager()
{
	if (!bBoundToDamageManager)
	{
		return;
	}
	
	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(GetOwner());
	if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageComponent))
	{
		ICombatDamageManagerInterface::Execute_UnbindFromKnockedDownStateChangedDelegate(DamageComponent, this);
	}

	bBoundToDamageManager = false;
}

void UNinjaCombatCharacterMovementComponent::UnbindFromDefenseManager()
{
	if (!bBoundToDefenseManager)
	{
		return;
	}
	
	UActorComponent* DefenseComponent = UNinjaCombatFunctionLibrary::GetDefenseManagerComponent(GetOwner());
	if (UNinjaCombatFunctionLibrary::IsValidDefenseManagerComponent(DefenseComponent))
	{
		ICombatDefenseManagerInterface::Execute_UnbindFromBlockingStateChangedDelegate(DefenseComponent, this);
	}

	bBoundToDefenseManager = false;
}

bool UNinjaCombatCharacterMovementComponent::IsFullyBoundToCombatSystem() const
{
	return bBoundToCombatManager && bBoundToDamageManager && bBoundToDefenseManager;
}

void UNinjaCombatCharacterMovementComponent::HandleKnockedDownStateChanged_Implementation(UActorComponent* DamageManager, bool const bNewIsKnockedDown)
{
	Execute_SetKnockedDown(this, bNewIsKnockedDown);
}

void UNinjaCombatCharacterMovementComponent::HandleBlockingStateChanged_Implementation(UActorComponent* DefenseManager, const bool bNewIsBlocking)
{
	Execute_SetBlocking(this, bNewIsBlocking);
	if (bStrafeWhileBlocking)
	{
		Execute_SetStrafing(this, bNewIsBlocking);
	}
}

void UNinjaCombatCharacterMovementComponent::SetKnockedDown_Implementation(const bool bNewIsKnockedDown)
{
	bIsKnockedDown = bNewIsKnockedDown;
	MaxWalkSpeed = bIsKnockedDown ? KnockedDownSpeed : DefaultWalkSpeed;
}

void UNinjaCombatCharacterMovementComponent::SetBlocking_Implementation(bool const bNewIsBlocking)
{
	bIsBlocking = bNewIsBlocking;
	
	if (bIsBlocking)
	{
		MaxWalkSpeed = BlockingWalkSpeed;
		MaxAcceleration = BlockingAcceleration;
		BrakingDecelerationWalking = BlockingDeceleration;
	}
	else
	{
		MaxWalkSpeed = bIsStrafing ? StrafingWalkSpeed : DefaultWalkSpeed;
		MaxAcceleration = bIsStrafing ? StrafingAcceleration : DefaultAcceleration;
		BrakingDecelerationWalking = bIsStrafing ? StrafingDeceleration : DefaultDeceleration;	
	}
}

void UNinjaCombatCharacterMovementComponent::SetStrafing_Implementation(const bool bNewIsStrafing)
{
	bIsStrafing = bNewIsStrafing;
	if (bIsStrafing)
	{
		bOrientRotationToMovement = false;
		bUseControllerDesiredRotation = true;

		MaxWalkSpeed = bIsBlocking ? BlockingWalkSpeed : StrafingWalkSpeed;
		MaxAcceleration = bIsBlocking ? BlockingAcceleration : StrafingAcceleration;
		BrakingDecelerationWalking = bIsBlocking ? BlockingDeceleration : StrafingDeceleration;
	}
	else
	{
		bOrientRotationToMovement = true;
		bUseControllerDesiredRotation = false;

		MaxWalkSpeed = bIsBlocking ? BlockingWalkSpeed : DefaultWalkSpeed;
		MaxAcceleration = bIsBlocking ? BlockingAcceleration : DefaultAcceleration;
		BrakingDecelerationWalking = bIsBlocking ? BlockingDeceleration : DefaultDeceleration;
	}
}

void UNinjaCombatCharacterMovementComponent::SetMaxWalkSpeed(const float NewMaxSpeed)
{
	MaxWalkSpeed = NewMaxSpeed;
	DefaultWalkSpeed = NewMaxSpeed;
}

void UNinjaCombatCharacterMovementComponent::SetStrafingWalkSpeed(const float NewMaxSpeed)
{
	StrafingWalkSpeed = NewMaxSpeed;
}

void UNinjaCombatCharacterMovementComponent::SetBlockingWalkSpeed(const float NewMaxSpeed)
{
	BlockingWalkSpeed = NewMaxSpeed;
}