// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "GameplayTagAssetInterface.h"
#include "GameplayTagContainer.h"
#include "Engine/EngineTypes.h"
#include "Engine/HitResult.h"
#include "GameFramework/Pawn.h"
#include "Types/EMeleeScanMode.h"
#include "NinjaCombatMeleeScan.generated.h"

class UGameplayEffect;
class UMeshComponent;
class UShapeComponent;

/**
 * Represents a Melee Scan happening in the Combat System.
 */
UCLASS(Blueprintable, BlueprintType)
class NINJACOMBAT_API UNinjaCombatMeleeScan : public UObject, public IGameplayTagAssetInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Determines if the Debug Mode is activated for this scan's execution.
	 *
	 * In debug mode, the scans will draw lines or spheres displaying targets that were collected
	 * and will be returned on each call to the Scan For Targets function.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee Scan")
	bool bEnableDebug;
	
	UNinjaCombatMeleeScan();

	// -- Begin GameplayTagAssetInterface implementation
	virtual void GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const final override;
	// -- End GameplayTagAssetInterface implementation
	
	/**
	 * Creates a new instance of the Melee Scan for line traces and sweeps.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan", DisplayName = "New Melee Scan Instance (Line Trace/Sweeps")
	static UNinjaCombatMeleeScan* NewInstance(TSubclassOf<UNinjaCombatMeleeScan> MeleeScanClass, AActor* Owner,
		AActor* Instigator, AActor* Causer, UMeshComponent* ScanMesh, const TArray<FName>& SocketNames, TArray<TEnumAsByte<ECollisionChannel>> ScanChannels,
		EMeleeScanMode ScanMode, FVector ShapeDimensions = FVector::ZeroVector, float Duration = 1.5f);

	/**
	 * Creates a new instance of the Melee Scan using a collision component overlap.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan", DisplayName = "New Melee Scan Instance (Component Overlap)")
	static UNinjaCombatMeleeScan* NewComponentOverlapInstance(TSubclassOf<UNinjaCombatMeleeScan> MeleeScanClass, AActor* Owner,
		AActor* Instigator, AActor* Causer, UShapeComponent* OverlapComponent, float Duration = 1.5f);	
	
	/**
	 * Informs if this scan is a parry scan. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	bool IsParry() const;

	/**
	 * Informs if this scan can be parried.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	bool CanBeParried() const;
	
	/**
	 * Gets the instigator for this scan.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	AActor* GetInstigator() const { return Instigator; }

	/**
	 * Gets the causer for this scan, which may be the character or a weapon.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	AActor* GetCauser() const { return Causer; }

	/**
	 * Returns a duration for this Melee Scan.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	float GetDuration() const { return Duration; }
	
	/**
	 * Checks if this instance has valid data for a Melee Scan.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	virtual bool HasValidScanData() const;

	/** 
	 * Provides the collision shape (box, capsule, etc.).
	 * This considers either the default shape or adjusted with leniency.
	 */
	FCollisionShape GetScanCollisionShape() const;
	
	/**
	 * Provides the last positions scanned for each socket.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	TMap<FName, FVector> GetLastSocketPositions() const { return LastSocketPositions; }

	/**
	 * Provides all targets that were hit during this scan.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	TArray<FHitResult> GetConsolidatedHits() const { return ConsolidatedHits; }
	
	/**
	 * Provides a Gameplay Effect used to override the original hit.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	virtual TSubclassOf<UGameplayEffect> GetMeleeHitOverride() const;

	/**
	 * Provides the Gameplay Tag for the cue.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Melee Scan")
	FGameplayTag GetTrailGameplayCueTag() const { return TrailGameplayCueTag; }

	/**
	 * Tags added to this melee scan.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan")
	void AppendGameplayTags(FGameplayTagContainer TagsToAdd);

	/** 
	 * Enables and adds leniency to this scan.
	 *
	 * Leniency modifies a shape (Box, Capsule, Sphere) to apply a factor. This way the 
	 * animation source is unchanged but the scan can be adapted to different situations.
	 *
	 * Here are some directions to be considered for leniency:
	 * 
	 * - 0.0f			Very precise. The exact shape dimensions provided will be kept.
	 * - 2.0f			Slightly forgiving. Mostly to accomodate edges and tips.
	 * - 5.0f			Adjusted fast attacks that should land and be forgiving.
	 * - 8.0f			Very forgiving, meant for arcade/brawlers.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan")
	void AddLeniency(float NewLeniency);
	
	/**
	 * Sets the Melee Hit override for this class.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan")
	void SetMeleeHitOverride(const TSubclassOf<UGameplayEffect>& NewMeleeHitOverride);

	/**
	 * Sets the new Gameplay Cue Tag for the trail.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan")
	void SetTrailGameplayCue(UPARAM(meta = (Categories = "GameplayCue")) FGameplayTag NewTrailGameplayCueTag);
	
	/**
	 * Snapshots all socket positions from the current mesh.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Melee Scan")
	virtual void SnapshotSocketPositions();
	
	/**
	 * Scan for targets, considering the setup represented by this instance.
	 *
	 * The scan is done by collecting targets between the previous and current Socket Positions
	 * in the provided Mesh Component. Anything hit in between will be added to the result array.
	 * 
	 * @param OutHits
	 *		All Hit Results collected for this scan.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Melee Scan")
	void ScanForTargets(TArray<FHitResult>& OutHits);

protected:

	/** If set to true, allows multiple hits on the same target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee Scan")
	bool bAllowMultipleHitsOnSameTarget;
	
	/** Maximum duration for this scan if not deliberately cancelled. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee Scan")
	float Duration;
	
	/** Deliberately enables/disables leniency. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee Scan", meta = (InlineEditConditionToggle))
	bool bApplyLeniency;
	
	/** Modifier to the shape to adjust its shape. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Melee Scan", meta = (EditCondition = "bApplyLeniency"))
	float Leniency;
	
	/** Actor that has triggered this scan. */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TObjectPtr<AActor> ScanOwner;

	/** Instigator for this scan. */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TObjectPtr<APawn> Instigator;

	/** Causer of this scan. */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TObjectPtr<AActor> Causer;
	
	/** The Mesh Component from which the scan will execute. */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TObjectPtr<UMeshComponent> ScanMesh;

	/**
	 * Sockets used for the Melee Scan.
	 *
	 * Most melee weapons will only have one set of sockets, but the reason why this is separate from
	 * the weapon itself is to allow different melee scans to be performed by different parts of the
	 * same weapon, which may be the case for something like a dual-blade.
	 *
	 * If the scan is set to be performed by the owner directly (i.e. a punch or kick), then these
	 * sockets must be present in the owner's mesh and, as before, it may refer to different parts
	 * of the mesh such as the hands or feet.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TArray<FName> SocketNames;

	/**
	 * Channels used for the scan.
	 *
	 * Set by default in the Combat System Settings, but can be overriden in this scan data to any
	 * other channel that may be more appropriate for this particular case (which is recommended).
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TArray<TEnumAsByte<ECollisionChannel>> ScanChannels;
	
	/**
	 * Scan Mode to be used.
	 *
	 * Some melee systems may benefit from a Line Trace where others would benefit better from a
	 * Sphere Trace. This setting allows you to adjust them on a per-scan basis. Depending on how
	 * your collisions are set up, you may need to change the scan channel too.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	EMeleeScanMode ScanMode;

	/**
	 * Gameplay Effect that overrides the one set in the ability.
	 * Useful when the same montage have many attacks that require different types of damage.
	 */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	TSubclassOf<UGameplayEffect> MeleeHitOverride;

	/** Gameplay Cue Tag for the Melee Scan cosmetics (Weapon Trails). */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	FGameplayTag TrailGameplayCueTag;

	/** Additional tags that can further identify this melee scan. */
	UPROPERTY(BlueprintReadOnly, Category = "Melee Scan")
	FGameplayTagContainer MeleeScanTags;
	
	/** Shape used for the scan, if the scan mode is set to use a sweep. */
	FCollisionShape ScanShape;
	
	/** Primitive component used for simple overlap detections. */
	UPROPERTY()
	TObjectPtr<UShapeComponent> OverlapComponent;
	
	/** Last positions scanned for each socket. */
	TMap<FName, FVector> LastSocketPositions;

	/** Targets that were hit during this scan. */
	TArray<FHitResult> ConsolidatedHits;

	/** Determines all actors that should be ignored in a hit-scan. */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Melee Scan")
	TArray<AActor*> GetIgnoredActors() const;

	/** 
	 * Scans for targets using a component overlap set in the instance.
	 */
	void ScanUsingComponentOverlap(TArray<FHitResult>& OutHits);

	/** 
	 * Resolves the overlap, retrieving an actual hit.
	 */
	virtual bool ResolveOverlapHit(const FOverlapInfo& Overlap, FHitResult& OutHit) const;
	
	/** 
	 * Creates the resolution shape that should be used for hit confirmation.
	 * 
	 * The shape is created using the original shape collision component, but with smaller
	 * dimensions so we attempt to find a more precise location for the hit.
	 */
	virtual FCollisionShape MakeResolutionShapeFromComponent() const;
	
	/** 
	 * Evaluates a hit from the resolution shape, trying to find the best collider.
	 */
	virtual bool SelectResolvedHit(const FOverlapInfo& Overlap, const TArray<FHitResult>& Hits, FHitResult& OutHit) const;
	
	/** 
	 * Scans for targets using the current scan mode and considering hte provided socket.
	 */
	void ScanSocket(const FName& SocketName, TArray<FHitResult>& OutHits, const FCollisionObjectQueryParams& ObjectParams, const FCollisionQueryParams& TraceParams);
	
	/** 
	 * Scans for targets using line traces between socket positions.
	 */
	void PerformLineTracesForSocket(const FName& SocketName, const FVector& LastSocketPosition, const FVector& SocketPosition, TArray<FHitResult>& OutHitResults, const FCollisionObjectQueryParams& ObjectParams, const FCollisionQueryParams& TraceParams);
	
	/** 
	 * Evaluates a hit to see if it should be registered or not.
	 */
	bool TryRegisterHit(const FHitResult& NewHit, TArray<FHitResult>& OutHits);
	
	/**
	 * Creates the object parameters used for the scan query.
	 */
	virtual FCollisionObjectQueryParams CreateObjectParams() const;

	/**
	 * Creates the trace parameter used for the scan query.
	 */
	virtual FCollisionQueryParams CreateTraceParams() const;
	
private:

	void DrawScanLine(const FVector& StartPosition, const FVector& EndPosition) const;
	void DrawScanSweep(const FVector& StartPosition, const FVector& EndPosition) const;
	void DrawResolutionShape(const FVector& StartPosition, const FVector& EndPosition, const FCollisionShape ResolutionShape) const;
	void DrawDebugSweptShape(const FVector& StartPosition, const FVector& EndPosition, const FCollisionShape& Shape, const FColor& Color) const;
	void DrawComponentOverlap() const;
	void DrawNewTarget(const FHitResult& NewHit) const;
	
};
