// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Animation/NinjaCombatAnimNotifyState.h"
#include "Engine/EngineTypes.h"
#include "Types/ECombatAbilitySource.h"
#include "Types/EMeleeScanMode.h"
#include "AnimNotifyState_MeleeScan.generated.h"

class UMeshComponent;
class UShapeComponent;
class UGameplayEffect;
class UNiagaraComponent;
class UNinjaCombatMeleeScan;

/**
 * Sends Gameplay Events to start and stop melee scans.
 */
UCLASS(meta = (DisplayName = "Melee Scan"))
class UAnimNotifyState_MeleeScan : public UNinjaCombatAnimNotifyState
{
	
	GENERATED_BODY()

public:

	/** Defines where the melee scan source comes from. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan")
	ECombatAbilitySource Source;

	/** Gameplay tag query used to resolve the active weapon when the scan source is set to Weapon. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (EditCondition = "Source == ECombatAbilitySource::Weapon", EditConditionHides))
	FGameplayTagQuery WeaponQuery;

	/** Defines how the melee scan detects targets. Different modes require different supporting data. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan")
	EMeleeScanMode ScanMode;

	/** Enables resolving the scan component using a gameplay tag instead of the default source. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (InlineEditConditionToggle))
	bool bUsesComponentTag;

	/**
	 * Gameplay tag used to locate the mesh or shape component that participates in the melee scan.
	 * This is useful when the source actor contains multiple valid melee components.
	 */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (EditCondition = "bUsesComponentTag"))
	FGameplayTag ComponentTag;	
	
	/** Prefix used to collect socket names from the source mesh for socket-based scans. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (EditCondition = "ScanMode != EMeleeScanMode::ComponentOverlap", EditConditionHides))
	FName ScanSocketPrefix;

	/** 
	 * Collision channels used to collect targets during the melee scan. 
	 * They are used by sweeps and resolution checks for component overlaps.
	 */
	UPROPERTY(EditAnywhere, Category = "Melee Scan")
	TArray<TEnumAsByte<ECollisionChannel>> ScanChannels;

	/** Half extents used when performing a box sweep scan. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (EditCondition = "ScanMode == EMeleeScanMode::BoxSweep", EditConditionHides))
	FVector BoxHalfExtent;

	/** Dimensions used for capsule sweep scans. X and Y define the radius, Z defines the half height. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (EditCondition = "ScanMode == EMeleeScanMode::CapsuleSweep", EditConditionHides))
	FVector CapsuleExtent;

	/** Radius used for sphere sweep scans. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", meta = (EditCondition = "ScanMode == EMeleeScanMode::SphereSweep", EditConditionHides))
	float SphereRadius;

	/**
	 * Optional Gameplay Effect that overrides the effect applied by the owning ability.
	 * Useful when different attacks within the same montage require distinct effects.
	 */
	UPROPERTY(EditAnywhere, Category = "Melee Scan")
	TSubclassOf<UGameplayEffect> MeleeHitClassOverride;

	/** Class used to instantiate the melee scan logic. Defaults to Combat Settings. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan", NoClear)
	TSubclassOf<UNinjaCombatMeleeScan> MeleeScanClass;

	/** Gameplay tags applied to the melee scan instance. Can drive conditional combat behavior. */
	UPROPERTY(EditAnywhere, Category = "Melee Scan")
	FGameplayTagContainer MeleeScanTags;

	/** Gameplay Cue triggered for cosmetic effects such as weapon trails. */
	UPROPERTY(EditAnywhere, Category = "Weapon Trail", meta = (Categories = "GameplayCue"))
	FGameplayTag MeleeScanGameplayCueTag;
	
	UAnimNotifyState_MeleeScan();
	
	// -- Begin Anim Notify State implementation
	virtual void NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, float TotalDuration, const FAnimNotifyEventReference& EventReference) override;
	virtual void HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation) override;
	virtual FString GetNotifyName_Implementation() const override;
	// -- End Anim Notify State implementation

protected:

	/** Source mesh obtained used by the scan. */
	UPROPERTY()
	TObjectPtr<UMeshComponent> ScanMeshComponent;
	
	/** Shape component used for overlap collisions. */
	UPROPERTY()
	TObjectPtr<UShapeComponent> OverlapComponent;

	/**
	 * Internal helper method that allows subclasses to fully cancel the scan.
	 * At this stage, all required variables should be set.
	 */
	virtual bool CanExecuteScan();

	/** 
	 * Creates a vector with appropriate shape dimensions, based on our setup. 
	 */
	FVector BuildShapeDimensions() const;
	
	/**
	 * Attempts to retrieve the weapon represented by the mesh.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Animation|Notify States|Melee Scan")
	AActor* TryFindSelectedWeapon(const AActor* Owner);

	/**
	 * Attempts to retrieve the Scan Mesh using the current setup.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Animation|Notify States|Melee Scan")
	void InitializeForLineTraceOrSweep(const AActor* AssetSource);

	/** 
	 * Attempts to retrieve the Shape Component using the current setup. 
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Animation|Notify States|Melee Scan")
	void InitializeForComponentOverlap(const AActor* AssetSource);
	
	/**
	 * Ends the melee scan, unregistering it with the Combat Manager.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Animation|Notify States|Melee Scan")
	virtual void EndMeleeScan(USkeletalMeshComponent* MeshComp);

	/**
	 * Creates the Scan Instance from the parameters in this class.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "Melee Scan")
	UNinjaCombatMeleeScan* CreateMeleeScanInstance(AActor* Owner, AActor* Causer, float Duration) const;
	
private:

	/** Tracks if this scan has started. */
	bool bHasStarted;
	
	/** Tracks if this scan has already ended. */
	bool bHasEnded;
	
	/** Identifier for the melee scan request. */
	int32 RequestId;

	/** Sockets used in the scan. */
	TArray<FName> ScanSocketNames;
	
#if WITH_EDITOR
public:

	virtual bool CanEditChange(const FProperty* InProperty) const override;
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
	
#endif
};
