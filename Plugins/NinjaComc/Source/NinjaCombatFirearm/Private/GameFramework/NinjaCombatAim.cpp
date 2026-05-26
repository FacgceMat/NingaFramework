// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatAim.h"

#include "NinjaCombatLog.h"
#include "NinjaCombatSubsystem.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "GameFramework/NinjaCombatAimAssist.h"
#include "Interfaces/CombatRangedInterface.h"

void UNinjaCombatAim::PerformAimRequest(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& OutResult) const
{
	if (!IsValid(Avatar) || !IsValid(Firearm))
	{
		return;
	}

	ComputeBaseAim(Avatar, Firearm, OutResult);
	if (OutResult.bValid)
	{
		GeneratePelletLayout(Avatar, Firearm, OutResult);
		ApplyAimModifiers(Avatar, Firearm, OutResult);
	}
}

bool UNinjaCombatAim::ComputeAimFrame(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FVector& OutSource, FVector& OutDirection) const
{
	const AActor* Weapon = Firearm->GetOwner();
	if (!IsValid(Weapon) || !Weapon->Implements<UCombatRangedInterface>())
	{
		return false;
	}

	OutSource = Weapon->GetActorLocation();
	FRotator Rotation = Weapon->GetActorRotation();

	if (MuzzleSocketName != NAME_None)
	{
		const UMeshComponent* Mesh = ICombatRangedInterface::Execute_GetProjectileSourceMesh(Weapon, MuzzleSocketName);
		if (IsValid(Mesh))
		{
			const FTransform SocketTransform = Mesh->GetSocketTransform(MuzzleSocketName);
			OutSource = SocketTransform.GetLocation();
			Rotation = SocketTransform.GetRotation().Rotator();
		}
	}

	OutDirection = Rotation.Vector();
	return !OutDirection.IsNearlyZero();
}

void UNinjaCombatAim::ComputeBaseAim_Implementation(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& OutResult) const
{
	FVector Source;
	FVector Direction;

	if (!ComputeAimFrame(Avatar, Firearm, Source, Direction))
	{
		return;
	}

	const FCombatFirearmAimIntent& AimIntent = Firearm->GetAimIntent();
	if (AimIntent.bHasValidAim)
	{
		const FVector AimIntentDirection = AimIntent.AimDirection;
		if (!AimIntentDirection.IsNearlyZero())
		{
			Direction = AimIntentDirection.GetSafeNormal();
		}
	}

	const UNinjaCombatAimAssist* AimAssist = Firearm->GetAimAssist();
	if (IsValid(AimAssist))
	{
		FVector AssistedDirection;
		if (AimAssist->ResolveAimAssist(Avatar, Firearm, AimIntent, Source, Direction, AssistedDirection))
		{
			Direction = AssistedDirection.GetSafeNormal();
		}
	}

	OutResult.SourceLocation = Source;
	OutResult.BaseAimRotation = Direction.Rotation();
	OutResult.bValid = true;
}

void UNinjaCombatAim::GeneratePelletLayout_Implementation(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& InOutResult) const
{
	const int32 PelletCount = FMath::Max(1, Firearm->GetPelletsPerShot());
	
	InOutResult.Pellets.Reset();
	InOutResult.Pellets.Reserve(PelletCount);
	
	for (int32 PelletIdx = 0; PelletIdx < PelletCount; PelletIdx++)
	{
		FAimPelletResult& Pellet = InOutResult.Pellets.AddDefaulted_GetRef();
		Pellet.PelletId = PelletIdx;
		Pellet.AimRotation = InOutResult.BaseAimRotation;
		
		COMBAT_LOG_ARGS(VeryVerbose, "Added pellet %d with aim rotation %s.", PelletIdx, *Pellet.AimRotation.ToCompactString());
	}
}

void UNinjaCombatAim::ApplyAimModifiers(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& InOutResult) const
{
	const float Precision = FMath::Clamp(Firearm->GetCurrentPrecision(), 0.f, 1.f);
	const float HalfConeDegrees = Firearm->GetSpreadAngle() * 0.5f;

	const float Deviation = HalfConeDegrees * (1.f - Precision);
	if (Deviation <= 0.f)
	{
		return;
	}

	for (FAimPelletResult& Pellet : InOutResult.Pellets)
	{
		const float RandomYaw = UNinjaCombatSubsystem::Get(Avatar).GetRandomFloatInRange(-Deviation, Deviation);
		Pellet.AimRotation.Yaw += RandomYaw;
		
		const float RandomPitch = UNinjaCombatSubsystem::Get(Avatar).GetRandomFloatInRange(-Deviation, Deviation);
		Pellet.AimRotation.Pitch += RandomPitch;
		
		COMBAT_LOG_ARGS(VeryVerbose, "Modified pellet %d rotation to %s.", Pellet.PelletId, *Pellet.AimRotation.ToCompactString());
	}
}
