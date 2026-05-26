// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "NinjaCombatTags.h"
#include "Types/FDamageEntry.h"
#include "FDamageResolution.generated.h"

/**
 * Context shared by the Damage Outcome pipeline.
 *
 * This context starts from the final resolved damage entry and allows ordered outcomes
 * to coordinate fatal-hit handling, select the final gameplay event, and stop further
 * processing as needed/appropriate.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FDamageOutcomeContext
{
	
	GENERATED_BODY()

	/** Final resolved damage entry that triggered the outcome pipeline. */
	UPROPERTY(BlueprintReadOnly, Category = "Damage Outcome")
	FDamageEntry DamageEntry;

	/** Whether the incoming hit was fatal when the pipeline started. */
	UPROPERTY(BlueprintReadOnly, Category = "Damage Outcome")
	bool bWasFatalInitially = false;

	/**
	 * Whether the hit is still considered fatal after outcomes executed so far.
	 * Fatal resolution outcomes such as Last Stand or Knockdown can clear this flag.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Damage Outcome")
	bool bFatalPending = false;

	/** Whether an outcome requested the pipeline to stop immediately. */
	UPROPERTY(BlueprintReadWrite, Category = "Damage Outcome")
	bool bStopProcessing = false;

	/**
	 * Final gameplay event to broadcast for this damage.
	 *
	 * Defaults to damage received, but fatal resolution outcomes can change it to
	 * knocked down, death, or any other event that better represents the result.
	 */
	UPROPERTY(BlueprintReadWrite, Category = "Damage Outcome")
	FGameplayTag ResolvedDamageEventTag = FGameplayTag::EmptyTag;

	/** Tags describing which outcomes handled this hit. */
	UPROPERTY(BlueprintReadWrite, Category = "Damage Outcome")
	FGameplayTagContainer OutcomeTags = FGameplayTagContainer::EmptyContainer;

	/** All gameplay cues that should be triggered by the outcome. */
	UPROPERTY(BlueprintReadWrite, Category = "Damage Outcome", meta = (Categories = "GameplayCue"))
	FGameplayTagContainer GameplayCueTags;
	
	FDamageOutcomeContext()
		: ResolvedDamageEventTag(Tag_Combat_Event_Damage_Received)
	{
		GameplayCueTags.AddTagFast(Tag_GameplayCue_Combat_Hit);
	}

	explicit FDamageOutcomeContext(const FDamageEntry& InDamageEntry)
		: DamageEntry(InDamageEntry)
		, ResolvedDamageEventTag(Tag_Combat_Event_Damage_Received)
	{
		bWasFatalInitially = InDamageEntry.IsFatalHit();
		bFatalPending = bWasFatalInitially;
		GameplayCueTags.AddTagFast(Tag_GameplayCue_Combat_Hit);
	}

	/** Returns true if this hit started as fatal and still needs a fatal resolution. */
	bool NeedsFatalResolution() const
	{
		return bFatalPending;
	}

	/** Marks the fatal hit as resolved without stopping the whole outcome pipeline. */
	void ResolveFatalHit()
	{
		bFatalPending = false;
	}

	/** Marks the fatal hit as resolved and stops any further outcome processing. */
	void ResolveFatalHitAndStop()
	{
		bFatalPending = false;
		bStopProcessing = true;
	}

	/** Stops the outcome pipeline without changing fatal state. */
	void StopProcessing()
	{
		bStopProcessing = true;
	}
};