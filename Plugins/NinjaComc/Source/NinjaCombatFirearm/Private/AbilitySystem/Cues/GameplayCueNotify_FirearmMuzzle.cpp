// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Cues/GameplayCueNotify_FirearmMuzzle.h"

#include "TimerManager.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NinjaCombatFirearmTags.h"
#include "NinjaCombatLog.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Data/NinjaCombatFirearmDataAsset.h"
#include "Engine/World.h"
#include "Interfaces/CombatRangedInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

AGameplayCueNotify_FirearmMuzzle::AGameplayCueNotify_FirearmMuzzle()
{
	bAutoDestroyOnRemove = true;
	AutoDestroyDelay = 0.25f;
	GameplayCueTag = Tag_GameplayCue_Combat_Firearm_Muzzle;
}

bool AGameplayCueNotify_FirearmMuzzle::OnActive_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters)
{
	Initialize(Parameters);
	if (!HasValidData())
	{
		return false;
	}

	HandleWeaponFire(MyTarget, Parameters);
	return true;
}

bool AGameplayCueNotify_FirearmMuzzle::OnRemove_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters)
{
	COMBAT_LOG(VeryVerbose, "Removing muzzle cue.");
	Cleanup();
	return true;
}

bool AGameplayCueNotify_FirearmMuzzle::Recycle()
{
	COMBAT_LOG(VeryVerbose, "Recycling muzzle cue.");
	Cleanup();
	return Super::Recycle();
}

bool AGameplayCueNotify_FirearmMuzzle::HasValidData() const
{
	return FirearmComponentPtr.IsValid() 
		&& WeaponPtr.IsValid() 
		&& WeaponMeshPtr.IsValid();
}

void AGameplayCueNotify_FirearmMuzzle::Initialize(const FGameplayCueParameters& Parameters)
{
	FirearmComponentPtr = Cast<UNinjaCombatFirearmComponent>(Parameters.GetSourceObject());
	if (!FirearmComponentPtr.IsValid() || !IsValid(FirearmComponentPtr->GetFirearmData()))
	{
		COMBAT_LOG(Warning, "Attempt to initialize cue with an invalid firearm component!");
		return;
	}
	
	WeaponPtr = FirearmComponentPtr->GetOwner();
	if (!WeaponPtr.IsValid() || !WeaponPtr->Implements<UCombatRangedInterface>())
	{
		COMBAT_LOG(Warning, "Attempt to initialize cue with an invalid weapon!");
		return;
	}
	
	const AActor* Weapon = WeaponPtr.Get();
	const FName SocketName = FirearmComponentPtr->GetFirearmData()->MuzzleSocketName;
	WeaponMeshPtr = ICombatRangedInterface::Execute_GetProjectileSourceMesh(Weapon, SocketName);
}

bool AGameplayCueNotify_FirearmMuzzle::IsPredicted() const
{
	const UNinjaCombatFirearmComponent* Firearm = GetFirearmComponent();
	return IsValid(Firearm) && Firearm->IsPredictivelyFiring();
}

const AActor* AGameplayCueNotify_FirearmMuzzle::GetWeapon() const
{
	if (WeaponPtr.IsValid())
	{
		return WeaponPtr.Get();
	}
	return nullptr;
}

const UNinjaCombatFirearmComponent* AGameplayCueNotify_FirearmMuzzle::GetFirearmComponent() const
{
	if (FirearmComponentPtr.IsValid())
	{
		return FirearmComponentPtr.Get();
	}
	return nullptr;
}

void AGameplayCueNotify_FirearmMuzzle::HandleWeaponFire_Implementation(AActor* MyTarget, FGameplayCueParameters Parameters)
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}
	
	if (!bIsFirstShot && !ShouldContinueFiring())
	{
		COMBAT_LOG(Verbose, "Attempt to handle fire, but weapon should not continue firing after first shot.");
		Cleanup();
		return;
	}
	
	if (!FirearmComponentPtr.IsValid() || !WeaponMeshPtr.IsValid())
	{
		COMBAT_LOG(Verbose, "Attempt to handle fire, but firearm or weapon are now invalid.");
		return;
	}
	
	const FName SocketName = FirearmComponentPtr->GetFirearmData()->MuzzleSocketName;
	const FTransform MuzzleTransform = WeaponMeshPtr->GetSocketTransform(SocketName);
	TryPlayParticles(MuzzleTransform);
	TryPlaySound(MuzzleTransform);
	
	const FTimerDelegate TimerDelegate = FTimerDelegate::CreateUObject(this, &ThisClass::HandleWeaponFire, MyTarget, MoveTemp(Parameters));
	const float Interval = CalculateNextFireInterval();

	World->GetTimerManager().SetTimer(FireTimerHandle, TimerDelegate, Interval, false);
	
	COMBAT_LOG_ARGS(VeryVerbose, "Handled %s shot (%s). Next iteration in %f seconds", 
		bIsFirstShot ? TEXT("first") : TEXT("extra"), IsPredicted() ? TEXT("Predicted") : TEXT("Auth"), Interval);
	
	bIsFirstShot = false;
}

bool AGameplayCueNotify_FirearmMuzzle::ShouldContinueFiring() const
{
	if (!FirearmComponentPtr.IsValid())
	{
		return false;
	}
	
	if (FirearmComponentPtr->IsFiring())
	{
		// Authoritative firing always continues.
		return true;
	}

	if (FirearmComponentPtr->IsPredictivelyFiring())
	{
		// Predicted firing continues only for locally controlled clients.
		return true;
	}

	return false;
}


float AGameplayCueNotify_FirearmMuzzle::CalculateNextFireInterval() const
{
	if (!FirearmComponentPtr.IsValid())
	{
		return 0.f;
	}

	const float FireRate = FirearmComponentPtr->GetFireRate();
	if (FireRate <= 0.f)
	{
		return 0.f;
	}

	const float BaseInterval = 1.f / FireRate;

	// Authority or local prediction: fire immediately using the fire-rate directly.
	if (FirearmComponentPtr->WeaponOwnerHasAuthority() || FirearmComponentPtr->IsPredictivelyFiring())
	{
		return BaseInterval;
	}

	// Remote clients must align with the server time.
	const float ServerStartTime = FirearmComponentPtr->GetReplicatedFireData().GetServerStartTimeSeconds();
	const float LocalTime = GetWorld()->GetTimeSeconds();

	const float Elapsed = FMath::Max(0.f, LocalTime - ServerStartTime);
	const float Diff = FMath::Fmod(Elapsed, BaseInterval);

	// Time until next server-aligned shot.
	const float CorrectedInterval = BaseInterval - Diff;

	return FMath::Clamp(CorrectedInterval, 0.001f, BaseInterval);
}

void AGameplayCueNotify_FirearmMuzzle::TryPlayParticles_Implementation(const FTransform& MuzzleTransform)
{
	if (!FirearmComponentPtr.IsValid())
	{
		return;
	}
	
	UNiagaraSystem* MuzzleParticles = FirearmComponentPtr->GetFirearmData()->MuzzleParticles;
	if (!IsValid(MuzzleParticles))
	{
		return;
	}

	UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, MuzzleParticles, 
		MuzzleTransform.GetLocation(), MuzzleTransform.GetRotation().Rotator());
}

void AGameplayCueNotify_FirearmMuzzle::TryPlaySound_Implementation(const FTransform& MuzzleTransform)
{
	if (!FirearmComponentPtr.IsValid())
	{
		return;
	}
	
	USoundBase* MuzzleSound = FirearmComponentPtr->GetFirearmData()->MuzzleSound;
	if (!IsValid(MuzzleSound))
	{
		return;
	}
	
	UGameplayStatics::PlaySoundAtLocation(this, MuzzleSound, MuzzleTransform.GetLocation());
}

void AGameplayCueNotify_FirearmMuzzle::Cleanup()
{
	const UWorld* World = GetWorld();
	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(FireTimerHandle);	
	}
	
	FirearmComponentPtr.Reset();
	WeaponPtr.Reset();
	WeaponMeshPtr.Reset();
	bIsFirstShot = true;
}
