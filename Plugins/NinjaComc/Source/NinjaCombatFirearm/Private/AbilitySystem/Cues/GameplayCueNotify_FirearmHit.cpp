// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Cues/GameplayCueNotify_FirearmHit.h"

#include "NiagaraFunctionLibrary.h"
#include "NinjaCombatFirearmTags.h"
#include "NinjaCombatSettings.h"
#include "AbilitySystem/Interfaces/CombatEffectContextProxyInterface.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Data/NinjaCombatFirearmDataAsset.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "Types/FCombatImpactCosmeticsTableRow.h"

UGameplayCueNotify_FirearmHit::UGameplayCueNotify_FirearmHit()
{
	GameplayCueTag = Tag_GameplayCue_Combat_Firearm_Hit;
	NearBlastScaleForBaseParticles = FVector(1.25f);
}

bool UGameplayCueNotify_FirearmHit::OnExecute_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	UWorld* World = MyTarget ? MyTarget->GetWorld() : nullptr;
	if (!World)
	{
		return false;
	}
	
	const FHitResult* Hit = Parameters.EffectContext.GetHitResult();
	if (!Hit)
	{
		return false;
	}
	
	FName SurfaceName = NAME_None;
	if (Hit->PhysMaterial.IsValid())
	{
		SurfaceName = Hit->PhysMaterial->GetFName();
	}
	
	UNinjaCombatFirearmComponent* Firearm = Cast<UNinjaCombatFirearmComponent>(Parameters.EffectContext.GetSourceObject());
	if (!IsValid(Firearm) || !IsValid(Firearm->GetFirearmData()))
	{
		return false;
	}
	
	const bool bIsNearBlast = IsNearBlast(Parameters.EffectContext);
	const FVector Location = Hit->ImpactPoint;
	const FRotator Rotation = FRotationMatrix::MakeFromZ(Hit->Normal).Rotator();
	const FVector NearBlastFallbackScale = bIsNearBlast ? NearBlastScaleForBaseParticles : FVector(1.f);

	Firearm->RequestImpactCosmetics(SurfaceName, [World, bIsNearBlast, Location, Rotation, NearBlastFallbackScale](const FCombatImpactCosmeticsTableRow& Row)
	{
		if (!IsValid(World))
		{
			return;
		}
		
		UNiagaraSystem* HitParticles = nullptr;
		FVector Scale = FVector(1.f);
		
		if (bIsNearBlast && Row.NearBlastParticles.IsValid())
		{
			// First try to load the near blast version of the effect.
			HitParticles = Row.NearBlastParticles.Get();
		}
		else if (Row.Particles.IsValid())
		{
			// For regular or missing near blast VFX, use the main VFX asset.
			// For the regular VFX, we might want to scale it, if it's a blast.
			//
			HitParticles = Row.Particles.Get();
			Scale = NearBlastFallbackScale;
		}

		if (IsValid(HitParticles))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(World, HitParticles, Location, Rotation, Scale);	
		}
		
		if (Row.Sound.IsValid())
		{
			USoundBase* HitSound = Row.Sound.Get(); 
			if (IsValid(HitSound))
			{
				UGameplayStatics::PlaySoundAtLocation(World, HitSound, Location);
			}
		}
	});
	
	return true;
}

bool UGameplayCueNotify_FirearmHit::IsNearBlast(const FGameplayEffectContextHandle& ContextHandle)
{
	const ICombatEffectContextProxyInterface* Proxy = GetDefault<UNinjaCombatSettings>()->GetDefaultEffectContextProxy();
	return Proxy && Proxy->IsFromNearBlast(ContextHandle.Get());
}
