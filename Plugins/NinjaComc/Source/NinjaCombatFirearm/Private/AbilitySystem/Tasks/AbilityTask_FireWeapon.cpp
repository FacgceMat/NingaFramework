// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Tasks/AbilityTask_FireWeapon.h"

#include "NinjaCombatFunctionLibrary.h"
#include "TimerManager.h"
#include "AbilitySystem/Abilities/CombatAbility_Shoot.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Engine/World.h"
#include "GameFramework/NinjaCombatAim.h"

UAbilityTask_FireWeapon* UAbilityTask_FireWeapon::FireWeapon(const TSubclassOf<UAbilityTask_FireWeapon> TaskClass, UGameplayAbility* OwningAbility, AActor* WeaponActor, UNinjaCombatFirearmComponent* FirearmComponent)
{
	check(IsValid(TaskClass));
	check(IsValid(OwningAbility));
	check(IsValid(WeaponActor) && WeaponActor->Implements<UCombatRangedInterface>())
	check(IsValid(FirearmComponent));
	
	UAbilityTask_FireWeapon* Task = NewFireWeaponTask<UAbilityTask_FireWeapon>(OwningAbility, TaskClass);
	Task->Weapon = WeaponActor;
	Task->Firearm = FirearmComponent;
	Task->Aim = FirearmComponent->GetAim();
	return Task;
}

void UAbilityTask_FireWeapon::Activate()
{
	Super::Activate();

	if (!IsValid(Weapon) || !IsValid(Firearm) || !IsValid(Aim))
	{
		static constexpr bool bSucceeded = false;
		OnWeaponFired.Broadcast(EFireWeaponResult::FireEnded,ShotIndex, bSucceeded, TArray<FFireRequestResult>());
		EndTask();
		return;
	}

	TryFire();
}

void UAbilityTask_FireWeapon::OnDestroy(const bool bInOwnerFinished)
{
	TryNotifyCeaseFire();
	
	const UWorld* World = GetWorld();
	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(FireTimer);
	}

	Super::OnDestroy(bInOwnerFinished);
}

bool UAbilityTask_FireWeapon::ShouldExecuteShot() const
{
	const FGameplayAbilityActorInfo* Info = Ability ? Ability->GetCurrentActorInfo() : nullptr;
	if (!Info)
	{
		return false;
	}

	if (Info->IsNetAuthority())
	{
		return true;
	}

	// Clients execute ONLY if locally controlled.
	return Info->IsLocallyControlled();
}

void UAbilityTask_FireWeapon::TryFire()
{
	// Task no longer valid or ability ended.
	if (!ShouldBroadcastAbilityTaskDelegates())
	{
		EndTask();
		return;
	}

	// Helper for all the times we'll end this task during failure states.
	auto BroadcastFailureAndEndTask = [this](const EFireWeaponResult& Result)
	{
		static constexpr bool bSucceeded = false;
		TryNotifyCeaseFire();
		OnWeaponFired.Broadcast(Result, ShotIndex, bSucceeded, TArray<FFireRequestResult>());
		EndTask();
	};
	
	// Missing runtime requirements.
	if (!IsValid(Weapon) || !IsValid(Firearm) || !IsValid(Aim))
	{
		BroadcastFailureAndEndTask(EFireWeaponResult::Failed);
		return;
	}

	// After first shot, intent must still be valid.
	if (bHasCommittedFirstShot && !Firearm->WantsToFire())
	{
		BroadcastFailureAndEndTask(EFireWeaponResult::FireEnded);
		return;
	}

	// Weapon cannot continue to fire (burst ended, ammo, etc.).
	if (!Firearm->CanFire())
	{
		BroadcastFailureAndEndTask(EFireWeaponResult::FireEnded);
		return;
	}

	// Fire exactly one shot (always committed).
	FireOnce();
	bHasCommittedFirstShot = true;

	const float Delay = Firearm->GetFireCooldownRemaining();
	if (Delay <= 0.f)
	{
		TryFire();
		return;
	}

	if (const UWorld* World = GetWorld())
	{
		static constexpr bool bLoop = false;
		World->GetTimerManager().SetTimer(FireTimer, this, &ThisClass::TryFire, Delay, bLoop);
	}
	else
	{
		EndTask();
	}
}

void UAbilityTask_FireWeapon::FireOnce()
{
	TArray<FFireRequestResult> Results;
	TSet<TWeakObjectPtr<AActor>> ConsumedActors;
	
	const int32 ThisShotIndex = ShotIndex++;
	
	if (!ShouldExecuteShot())
	{
		OnWeaponFired.Broadcast(EFireWeaponResult::ShotFired, ThisShotIndex, false, Results);
		return;
	}
	
	const AActor* Avatar = Ability ? Ability->GetAvatarActorFromActorInfo() : nullptr;
	if (!IsValid(Avatar))
	{
		OnWeaponFired.Broadcast(EFireWeaponResult::ShotFired, ThisShotIndex, false, Results);
		return;
	}

	TryNotifyOpenFire();
	
	FAimRequestResult AimResult;
	Aim->PerformAimRequest(Avatar, Firearm, AimResult);
	if (!AimResult.bValid || AimResult.Pellets.IsEmpty())
	{
		OnWeaponFired.Broadcast(EFireWeaponResult::ShotFired, ThisShotIndex, false, Results);
		return;
	}

	TryNotifyPreFire();
	
	const int32 ShotId = ThisShotIndex;
	const bool bShotStoppedByNearBlast = CollectNearBlastTargets(AimResult, Results, ConsumedActors);
	if (!bShotStoppedByNearBlast)
	{
		for (int32 PelletId = 0; PelletId < AimResult.Pellets.Num(); PelletId++)
		{
			const FAimPelletResult& Pellet = AimResult.Pellets[PelletId];
		
			FFireRequestResult FireRequestResult;
			FireRequestResult.ShotId = ShotId;
			FireRequestResult.PelletId = PelletId;
			FireRequestResult.StartLocation = AimResult.SourceLocation;
			FireRequestResult.AimRotation = Pellet.AimRotation;
			FireRequestResult.PenetrationPower = Firearm->GetPenetrationPower();
		
			if (HandleShot(FireRequestResult))
			{
				Results.Add(FireRequestResult);
			}
		}
	}
	
	Firearm->NotifyShotFired();
	OnWeaponFired.Broadcast(EFireWeaponResult::ShotFired, ThisShotIndex, true, Results);
}

void UAbilityTask_FireWeapon::TryNotifyOpenFire()
{
	if (!bNotifiedOpenFire)
	{
		if (IsPredicted())
		{
			Firearm->ConfirmOpenFirePredicted();
		}
		else if (AbilityHasAuthority())
		{
			Firearm->ConfirmOpenFire();	
		}
		
		bNotifiedOpenFire = true;
	}
}

void UAbilityTask_FireWeapon::TryNotifyPreFire()
{
	UCombatAbility_Shoot* ShootAbility = Cast<UCombatAbility_Shoot>(Ability);
	if (IsValid(ShootAbility))
	{
		const bool bFirstShot = ShotIndex == 0;
		ShootAbility->PrepareToFire(bFirstShot);
	}
}

void UAbilityTask_FireWeapon::TryNotifyCeaseFire()
{
	if (bNotifiedOpenFire)
	{
		if (IsValid(Firearm))
		{
			if (IsPredicted())
			{
				Firearm->ConfirmCeaseFirePredicted();
			}
			else if (AbilityHasAuthority())
			{
				Firearm->ConfirmCeaseFire();	
			}
		}
		
		bNotifiedOpenFire = false;
	}
}

FCollisionQueryParams UAbilityTask_FireWeapon::CreateNearBlastScanParameters() const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(NearBlast), false);
	Params.bReturnPhysicalMaterial = true;
	
	const AActor* Avatar = Ability->GetAvatarActorFromActorInfo();
	if (IsValid(Avatar))
	{
		TArray<AActor*> AttachedActors;
		Avatar->GetAttachedActors(AttachedActors);
		
		Params.AddIgnoredActor(Avatar);
		Params.AddIgnoredActors(AttachedActors);
	}
	
	return Params;
}

bool UAbilityTask_FireWeapon::CollectNearBlastTargets(const FAimRequestResult& AimResult, TArray<FFireRequestResult>& OutResults, TSet<TWeakObjectPtr<AActor>>& OutConsumedActors)
{
	if (!IsValid(Firearm) || !Firearm->HasNearBlast())
	{
		return false;
	}

	const float NearBlastRadius = Firearm->GetNearBlastRadius();
	const float NearBlastAngle = Firearm->GetNearBlastAngle();

	const FVector Start = AimResult.SourceLocation;
	const FVector Forward = AimResult.BaseAimRotation.Vector();
	const FVector End = Start + Forward * NearBlastRadius;

	TArray<FHitResult> Hits;

	const FCollisionShape Shape = FCollisionShape::MakeSphere(NearBlastRadius);
	const FCollisionQueryParams Params = CreateNearBlastScanParameters();

	GetWorld()->SweepMultiByChannel(Hits, Start, End, FQuat::Identity, Firearm->GetHitScanChannel(), Shape, Params);
	Hits.Sort([](const FHitResult& A, const FHitResult& B)
	{
		// Let's perform a deterministic check, finding the closest target first.
		return A.Distance < B.Distance;
	});

	for (const FHitResult& Hit : Hits)
	{
		AActor* HitActor = Hit.GetActor();
		if (!IsValid(HitActor) || OutConsumedActors.Contains(HitActor))
		{
			continue;
		}

		if (NearBlastAngle > 0.f)
		{
			const FVector ToHit = (Hit.ImpactPoint - Start).GetSafeNormal();
			const float Dot = FVector::DotProduct(Forward, ToHit);
			const float CosHalfAngle = FMath::Cos(FMath::DegreesToRadians(NearBlastAngle * 0.5f));

			if (Dot < CosHalfAngle)
			{
				// This target is outside the viable angle.
				continue;
			}
		}

		FFireRequestResult Result;
		Result.ShotId = ShotIndex;
		Result.PelletId = INDEX_NONE;
		Result.StartLocation = Start;
		Result.AimRotation = Forward.Rotation();
		Result.HitResults.Add(Hit);
		Result.bNearBlast = true;

		OutResults.Add(Result);
		OutConsumedActors.Add(HitActor);
	}

	DebugNearBlast(Start, Forward, NearBlastRadius, NearBlastAngle, Hits, OutConsumedActors);
	return OutResults.Num() > 0;
}

bool UAbilityTask_FireWeapon::AbilityHasAuthority() const
{
	if (!IsValid(Ability))
	{
		return false;
	}
	
	const FGameplayAbilityActivationInfo& Info = Ability->GetCurrentActivationInfoRef();
	return Ability->HasAuthority(&Info);
}

bool UAbilityTask_FireWeapon::HandleShot(FFireRequestResult& InOutResult)
{
	return false;
}

void UAbilityTask_FireWeapon::DebugNearBlast(const FVector& Start, const FVector& Forward, const float Radius,
	const float AngleDegrees, const TArray<FHitResult>& AllHits, const TSet<TWeakObjectPtr<AActor>>& AcceptedActors) const
{
#if WITH_EDITOR	
	if (InDebugMode())
	{
		const UWorld* World = GetWorld();
		if (!World)
		{
			return;
		}

		const float Duration = 1.0f;
		DrawDebugSphere(World, Start, Radius, 24, FColor::Yellow, false, Duration, 0, 1.5f);
		DrawDebugLine(World, Start, Start + Forward * Radius, FColor::Orange, false, Duration, 0, 2.0f);

		if (AngleDegrees > 0.f)
		{
			const FVector LeftDir = Forward.RotateAngleAxis(-AngleDegrees * 0.5f, FVector::UpVector);
			const FVector RightDir = Forward.RotateAngleAxis( AngleDegrees * 0.5f, FVector::UpVector);
			DrawDebugLine(World, Start, Start + LeftDir * Radius, FColor::Cyan, false, Duration, 0, 1.0f);
			DrawDebugLine(World, Start, Start + RightDir * Radius, FColor::Cyan, false, Duration, 0, 1.0f);
		}

		for (const FHitResult& Hit : AllHits)
		{
			const bool bAccepted = AcceptedActors.Contains(Hit.GetActor());
			const FColor Color = bAccepted ? FColor::Green : FColor::Red;
			DrawDebugPoint(World, Hit.ImpactPoint, 10.0f, Color, false, Duration);
		}		
	}
#endif	
}

