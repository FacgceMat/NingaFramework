// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Tasks/AbilityTask_FireHitScan.h"

#include "Components/NinjaCombatFirearmComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Interfaces/CombatIgnoredProjectileTargetsInterface.h"

#if WITH_EDITOR
#include "DrawDebugHelpers.h"
#endif

bool UAbilityTask_FireHitScan::HandleShot(FFireRequestResult& InOutResult)
{
	const UWorld* World = GetWorld();
	if (!IsValid(World) || !IsValid(Firearm) || !IsValid(Weapon))
	{
		return false;
	}
	
	const float Distance = Firearm->GetEffectiveDistance();
	const FVector StartLocation = InOutResult.StartLocation;
	const FVector AimRotation = InOutResult.AimRotation.Vector(); 
	
	InOutResult.bSuccessful = true;
	InOutResult.EndLocation = StartLocation + AimRotation * Distance;

	FCollisionQueryParams Params(SCENE_QUERY_STAT(NinjaCombat_HitScan), false);
	Params.bReturnPhysicalMaterial = true;

	Params.AddIgnoredActor(Weapon);
	
	const AActor* AvatarActor = GetAvatarActor();
	if (IsValid(AvatarActor))
	{
		Params.AddIgnoredActor(AvatarActor);
		
		TArray<AActor*> AttachedActors;
		AvatarActor->GetAttachedActors(AttachedActors);
		for (const AActor* AttachedActor : AttachedActors)
		{
			Params.AddIgnoredActor(AttachedActor);
		}
		
		if (AvatarActor->Implements<UCombatIgnoredProjectileTargetsInterface>())
		{
			TArray<AActor*> IgnoredActors;
			ICombatIgnoredProjectileTargetsInterface::Execute_GetIgnoredActorsForProjectile(AvatarActor, IgnoredActors);
			for (const AActor* IgnoredActor : IgnoredActors)
			{
				Params.AddIgnoredActor(IgnoredActor);
			}
		}
	}

	const ECollisionChannel TraceChannel = Firearm->GetHitScanChannel();
	
	TArray<FHitResult> HitResults;
	World->LineTraceMultiByChannel(HitResults, StartLocation, InOutResult.EndLocation, TraceChannel, Params);
	
	bool bBulletStopped = false;
	float CurrentPenetrationPower = InOutResult.PenetrationPower;
	
	for (FHitResult& Hit : HitResults)
	{
		if (bBulletStopped)
		{
			break;
		}
		
		float Resistance = 0.f; float RemainingPenetrationPower = 0.f;
		const EPenetrationResponse Response = Firearm->GetPenetrationResponse(Hit, CurrentPenetrationPower, Resistance, RemainingPenetrationPower);
		switch (Response)
		{
			case EPenetrationResponse::Ignore:
			{
				// Does not affect the bullet at all.
				continue;
			}
			case EPenetrationResponse::Block:
			{
				// Final hit, the bullet will stop. 
				InOutResult.HitResults.Add(Hit);
				bBulletStopped = true;
				CurrentPenetrationPower = 0;
				break;
			}			
			case EPenetrationResponse::Penetrate:
			{
				InOutResult.HitResults.Add(Hit);
				CurrentPenetrationPower = RemainingPenetrationPower;
				break;
			}
		}
	}
	
	InOutResult.PenetrationPower = CurrentPenetrationPower;	
	DebugShot(World, StartLocation, InOutResult);
	return true;
}

void UAbilityTask_FireHitScan::DebugShot(const UWorld* World, const FVector& StartLocation, const FFireRequestResult& Result) const
{
#if WITH_EDITOR	
	if (InDebugMode())
	{
		const float Duration = 1.0f;

		// Draw the full intended trace.
		DrawDebugLine(World, StartLocation, Result.EndLocation, FColor::White, false, Duration, 0, 0.5f);

		// Draw penetration segments.
		int32 SegmentCount = 0;
		FVector SegmentStart = StartLocation;
		for (const FHitResult& Hit : Result.HitResults)
		{
			const FColor Color = SegmentCount == 0 ? FColor::Green : FColor::Cyan;
			const FVector SegmentEnd = Hit.ImpactPoint;
			DrawDebugLine(World, SegmentStart, SegmentEnd, Color, false, Duration, 0, 2.0f);
			DrawDebugPoint(World, SegmentEnd, 8.0f, Color, false, Duration);
			SegmentStart = SegmentEnd;
			SegmentCount++;
		}

		// Final stop point.
		const FVector FinalEnd = Result.GetTraceEnd();
		const bool bStoppedByHit = (FinalEnd != Result.EndLocation);
		DrawDebugPoint(World, FinalEnd, 12.0f, bStoppedByHit ? FColor::Green : FColor::Red, false, Duration);
	}
#endif	
}