// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/CombatAbilityTargeting_Shot.h"

#include "AbilitySystemComponent.h"
#include "Abilities/GameplayAbility.h"
#include "AbilitySystem/Types/FGameplayAbilityTargetData_ShotHit.h"

FGameplayAbilityTargetDataHandle UCombatAbilityTargeting_Shot::Execute(const UGameplayAbility* Ability, const FWeaponFireContext& Context, const TArray<FFireRequestResult>& Results)
{
	FGameplayAbilityTargetDataHandle TargetData;

	if (!IsValid(Ability))
	{
		return TargetData;
	}

	UAbilitySystemComponent* ASC = Ability->GetAbilitySystemComponentFromActorInfo();
	if (!IsValid(ASC))
	{
		return TargetData;
	}

	for (const FFireRequestResult& Result : Results)
	{
		TArray<FHitResult> AggregatedValidResults;
		Result.AppendValidHitResults(AggregatedValidResults);
		
		// Always iterate, even without results. "No hits" is still a valid outcome for a shot!
		// The ability may still want to react (dry fire, tracer, spread, etc).
		//
		for (const FHitResult& Hit : AggregatedValidResults)
		{
			FGameplayAbilityTargetData_ShotHit* Entry = new FGameplayAbilityTargetData_ShotHit();
			Entry->HitResult = Hit;
			Entry->ShotIndex = Context.ShotIndex;
			Entry->bNearBlast = Result.bNearBlast;
			TargetData.Add(Entry);
		}		
	}

	// Prediction window is scoped to *this shot*.
	FScopedPredictionWindow ScopedPrediction(ASC, Context.PredictionKey);

	// Client to Server replication of targeting data.
	if (Context.bIsLocallyControlled && !Context.bIsAuthority)
	{
		const FPredictionKey& OriginalPredictionKey = Context.PredictionKey;
		const FPredictionKey& CurrentPredictionKey = ASC->ScopedPredictionKey;
		ASC->CallServerSetReplicatedTargetData(Context.AbilitySpecHandle, OriginalPredictionKey, TargetData, FGameplayTag(), CurrentPredictionKey);
	}

	// We do NOT consume target data here. Consumption is an ability-level responsibility.
	return TargetData;
}
