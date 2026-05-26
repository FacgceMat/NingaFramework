// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Cues/GameplayCueNotify_FirearmTracer.h"

#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NinjaCombatFirearmTags.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Components/MeshComponent.h"
#include "Interfaces/CombatRangedInterface.h"

UGameplayCueNotify_FirearmTracer::UGameplayCueNotify_FirearmTracer()
{
	MuzzleSocketName = TEXT("sMuzzle");
	EndLocationParameterName = TEXT("EndLocation");
	GameplayCueTag = Tag_GameplayCue_Combat_Firearm_Tracer;
}

bool UGameplayCueNotify_FirearmTracer::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	if (!IsValid(Tracer) || MuzzleSocketName == NAME_None)
	{
		return false;
	}
	
	FTransform MuzzleTransform;
	if (!GetMuzzleLocation(Parameters, MuzzleTransform))
	{
		return false;
	}
	
	const FVector StartLocation = MuzzleTransform.GetLocation();
	const FVector EndLocation = Parameters.Location;
	const FVector Direction = (EndLocation - StartLocation).GetSafeNormal();
	const FRotator TracerRotation = Direction.Rotation();
	
	UNiagaraComponent* SystemComponent = UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, Tracer, StartLocation, TracerRotation, FVector::OneVector, true, false);	
	if (!IsValid(SystemComponent))
	{
		return false;
	}
	
	SystemComponent->SetVectorParameter(EndLocationParameterName, EndLocation);
	SystemComponent->ActivateSystem(true);
	return true;
}

bool UGameplayCueNotify_FirearmTracer::GetMuzzleLocation(const FGameplayCueParameters& Parameters, FTransform& OutLocation) const
{
	const UNinjaCombatFirearmComponent* FirearmComponent = Cast<UNinjaCombatFirearmComponent>(Parameters.GetSourceObject());
	if (IsValid(FirearmComponent))
	{
		const AActor* Weapon = FirearmComponent->GetOwner();
		if (IsValid(Weapon) && Weapon->Implements<UCombatRangedInterface>())
		{
			const UMeshComponent* WeaponMesh = ICombatRangedInterface::Execute_GetProjectileSourceMesh(Weapon, MuzzleSocketName);
			OutLocation = WeaponMesh->GetSocketTransform(MuzzleSocketName);
			return true;
		}
	}	
	
	return false;
}

