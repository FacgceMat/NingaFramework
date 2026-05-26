// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "FCombatImpactCosmeticsTableRow.generated.h"

class UNiagaraSystem;
class USoundBase;
class UCameraShakeBase;

/**
 * Structure that defines cosmetics for certain surfaces.
 * In a datatable, row names should be based on the physical surface.
 */
USTRUCT(BlueprintType)
struct NINJACOMBATCORE_API FCombatImpactCosmeticsTableRow : public FTableRowBase
{
	
	GENERATED_BODY()

	/** Particles played on hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact Cosmetics")
	TSoftObjectPtr<UNiagaraSystem> Particles;

	/** Particles played on hit, from a near blast. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact Cosmetics")
	TSoftObjectPtr<UNiagaraSystem> NearBlastParticles;
	
	/** Trail played on hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact Cosmetics")
	TSoftObjectPtr<UNiagaraSystem> Trail;
	
	/** Sound asset used when on hit. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact Cosmetics")
	TSoftObjectPtr<USoundBase> Sound;

	/** Camera shake used on impact. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Impact Cosmetics")
	TSoftClassPtr<UCameraShakeBase> CameraShake;
	
	void GetSoftAssetPaths(TArray<FSoftObjectPath>& Paths) const
	{
		if (!Particles.IsNull()) { Paths.Add(Particles.ToSoftObjectPath()); }
		if (!Trail.IsNull()) { Paths.Add(Trail.ToSoftObjectPath()); }
		if (!Sound.IsNull()) { Paths.Add(Sound.ToSoftObjectPath()); }
		if (!CameraShake.IsNull()) { Paths.Add(CameraShake.ToSoftObjectPath()); }
	}
};