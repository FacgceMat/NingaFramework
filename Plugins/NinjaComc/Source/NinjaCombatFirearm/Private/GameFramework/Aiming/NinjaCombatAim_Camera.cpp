// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/Aiming/NinjaCombatAim_Camera.h"

#include "CollisionQueryParams.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/CombatRangedInterface.h"

bool UNinjaCombatAim_Camera::ComputeAimFrame(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FVector& OutSource, FVector& OutDirection) const
{
	check(IsValid(Firearm));

	const APawn* AvatarPawn = Cast<APawn>(Avatar);
	const APlayerController* PlayerController = IsValid(AvatarPawn) ? Cast<APlayerController>(AvatarPawn->GetController()) : nullptr;
	if (!IsValid(PlayerController))
	{
		return false;
	}

	FVector ViewLocation;
	FRotator ViewRotation;
	PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);

	const float EffectiveDistance = Firearm->GetEffectiveDistance();
	const FVector TraceStart = ViewLocation;
	const FVector TraceEnd = TraceStart + (ViewRotation.Vector() * EffectiveDistance);

	FHitResult Hit;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(NinjaCombat_CameraAim), false);
	QueryParams.AddIgnoredActor(AvatarPawn);

	TArray<AActor*> AttachedActors;
	AvatarPawn->GetAttachedActors(AttachedActors);
	QueryParams.AddIgnoredActors(AttachedActors);

	const UWorld* World = AvatarPawn->GetWorld();
	const bool bHit = World->LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, Firearm->GetHitScanChannel(), QueryParams);

	const FVector AimPoint = bHit ? Hit.ImpactPoint : TraceEnd;

	const AActor* Weapon = Firearm->GetOwner();
	if (!IsValid(Weapon) || !Weapon->Implements<UCombatRangedInterface>())
	{
		return false;
	}

	OutSource = Weapon->GetActorLocation();
	if (MuzzleSocketName != NAME_None)
	{
		const UMeshComponent* Mesh = ICombatRangedInterface::Execute_GetProjectileSourceMesh(Weapon, MuzzleSocketName);
		if (IsValid(Mesh))
		{
			OutSource = Mesh->GetSocketLocation(MuzzleSocketName);
		}
	}

	OutDirection = (AimPoint - OutSource).GetSafeNormal();
	return !OutDirection.IsNearlyZero();
}
