// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "GameplayTagContainer.h"
#include "Engine/HitResult.h" 
#include "GameFramework/Actor.h"
#include "FDamageCalculation.generated.h"

/**
 * Transfer object for the damage calculation input.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FDamageCalculationInput
{
	GENERATED_BODY()
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Calculation Input")
	TWeakObjectPtr<AActor> DamageInstigator = nullptr;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Calculation Input")
	TWeakObjectPtr<AActor> TargetActor = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Calculation Input")
	FHitResult HitResult;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Calculation Input")
	float Damage = 0.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Calculation Input")
	FGameplayTagContainer SourceTags = FGameplayTagContainer::EmptyContainer;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Calculation Input")
	FGameplayTagContainer TargetTags = FGameplayTagContainer::EmptyContainer;	
	
	/** Snapshot of all mitigation-relevant attributes. */
	UPROPERTY()
	TMap<FGameplayAttribute, float> AttributeSnapshot;	
	
	FDamageCalculationInput()
	{
		HitResult.Init();
	}
	
	AActor* GetDamageInstigator() const
	{
		return DamageInstigator.IsValid() && DamageInstigator->IsValidLowLevelFast() ?
			DamageInstigator.Get() : nullptr;
	}
	
	AActor* GetTargetActor() const
	{
		return TargetActor.IsValid() && TargetActor->IsValidLowLevelFast() ?
			TargetActor.Get() : nullptr;
	}

	void SetHitResult(const FHitResult* NewHitResult)
	{
		if (NewHitResult)
		{
			HitResult = *NewHitResult;
		}
	}
	
	float GetAttributeValue(const FGameplayAttribute& Attribute) const
	{
		if (const float* Found = AttributeSnapshot.Find(Attribute))
		{
			return *Found;
		}
		return 0.f;
	}	
};

/**
 * A mitigation entry, with a potential cost assigned to it.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FDamageMitigationEntry
{
	GENERATED_BODY()

	/** Identity of the mitigation stage. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Mitigation Entry")
	FGameplayTag MitigationTag;

	/** Amount of damage reduced by this mitigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Mitigation Entry")
	float DamageReduced = 0.f;

	/** Resource costs applied by this mitigation. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Mitigation Entry")
	TMap<FGameplayAttribute, float> ResourceCosts;

	/** Whether this mitigation cancelled further processing. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage Mitigation Entry")
	bool bCancelled = false;
};

/**
 * Transfer object for the damage calculation output.
 * 
 * Designed for a mitigation pipeline.
 * - Input is immutable.
 * - Output accumulates mitigation entries.
 * - Damage and resource costs are aggregated dynamically.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FDamageCalculationOutput
{
	GENERATED_BODY()

	/** Original damage before any modification. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float OriginalDamage = 0.f;

	/** Damage after modifier stages (but before mitigation reductions). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	float ModifiedDamage = 0.f;

	/** All mitigation entries applied during pipeline execution. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	TArray<FDamageMitigationEntry> MitigationEntries;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsCancelled = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsInvulnerable = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsModified = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsBlocked = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsDefended = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsBreaker = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsFullyAbsorbed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsPartiallyAbsorbed = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bHasDepletedAbsorption = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Modifier Flags")
	bool bIsFatal = false;

	/** All mitigation tags that successfully applied. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Mitigation Pipeline")
	FGameplayTagContainer Mitigations;

	FDamageCalculationOutput()
	{
	}

	FDamageCalculationOutput(const FDamageCalculationInput& Input)
	{
		OriginalDamage = Input.Damage;
		ModifiedDamage = Input.Damage;
	}

	/** Total damage reduced by all mitigation entries. */
	float GetMitigatedDamage() const
	{
		float Total = 0.f;

		for (const FDamageMitigationEntry& Entry : MitigationEntries)
		{
			Total += Entry.DamageReduced;
		}

		return Total;
	}

	/** Damage that will actually be applied after mitigation. */
	float GetAppliedDamage() const
	{
		const float BaseDamage = bIsModified ? ModifiedDamage : OriginalDamage;
		return FMath::Max(0.f, BaseDamage - GetMitigatedDamage());
	}

	/** Total resource cost across all mitigation entries for a given attribute. */
	float GetResourceCost(const FGameplayAttribute& Attribute) const
	{
		float Total = 0.f;
		for (const FDamageMitigationEntry& Entry : MitigationEntries)
		{
			if (const float* Found = Entry.ResourceCosts.Find(Attribute))
			{
				Total += *Found;
			}
		}
		return Total;
	}

	/** Total mitigation cost across all resources. */
	float GetTotalResourceCost() const
	{
		float Total = 0.f;
		for (const FDamageMitigationEntry& Entry : MitigationEntries)
		{
			for (const TPair<FGameplayAttribute, float>& Pair : Entry.ResourceCosts)
			{
				Total += Pair.Value;
			}
		}
		return Total;
	}

	/** Returns total damage reduced for a specific mitigation tag. */
	float GetMitigationByTag(const FGameplayTag& Tag) const
	{
		float Total = 0.f;
		for (const FDamageMitigationEntry& Entry : MitigationEntries)
		{
			if (Entry.MitigationTag == Tag)
			{
				Total += Entry.DamageReduced;
			}
		}
		return Total;
	}

	/** Safely adds a mitigation entry. */
	void AddMitigation(const FDamageMitigationEntry& Entry)
	{
		MitigationEntries.Add(Entry);
		if (Entry.MitigationTag.IsValid())
		{
			Mitigations.AddTag(Entry.MitigationTag);
		}
		if (Entry.bCancelled)
		{
			bIsCancelled = true;
		}
	}
	
	/** Checks a remaining resource, for an attribute, considering  */
	float GetRemainingResource(const FGameplayAttribute& Attribute, const float InitialValue) const
	{
		return FMath::Max(0.f, InitialValue - GetResourceCost(Attribute));
	}
	
	/** Provides the final and aggregated value to each resource cost. */
	TMap<FGameplayAttribute, float> GetAggregatedResourceCosts() const
	{
		TMap<FGameplayAttribute, float> Result;
		for (const FDamageMitigationEntry& Entry : MitigationEntries)
		{
			for (const TPair<FGameplayAttribute, float>& Pair : Entry.ResourceCosts)
			{
				Result.FindOrAdd(Pair.Key) += Pair.Value;
			}
		}
		return Result;
	}	
};
