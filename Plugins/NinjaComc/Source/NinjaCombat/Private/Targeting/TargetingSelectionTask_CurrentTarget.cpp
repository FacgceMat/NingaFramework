// Ninja Bear Studio Inc., all rights reserved.
#include "Targeting/TargetingSelectionTask_CurrentTarget.h"

#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/CombatProjectileInterface.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"
#include "Interfaces/Components/CombatTargetManagerInterface.h"
#include "TargetingSystem/TargetingSubsystem.h"
#include "Types/TargetingSystemTypes.h"

#if ENABLE_DRAW_DEBUG
#include "Engine/Canvas.h"
#endif

UTargetingSelectionTask_CurrentTarget::UTargetingSelectionTask_CurrentTarget(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bIgnoreSourceActor = true;
	bIgnoreInstigatorActor = true;
}

void UTargetingSelectionTask_CurrentTarget::Execute(const FTargetingRequestHandle& TargetingHandle) const
{
	SetTaskAsyncState(TargetingHandle, ETargetingTaskAsyncState::Executing);

	#if ENABLE_DRAW_DEBUG
	ResetSourceActorDebugString(TargetingHandle);
    #endif
	
	if (!TargetingHandle.IsValid())
	{
		CompleteTask(TargetingHandle);
		return;
	}

	const FTargetingSourceContext* SourceContext = FTargetingSourceContext::Find(TargetingHandle);
	if (SourceContext == nullptr)
	{
		CompleteTask(TargetingHandle);
		return;
	}

	const AActor* SourceActor = SourceContext->SourceActor;
	const UActorComponent* TargetManager = GetTargetManager(SourceActor);
	if (!UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetManager) && !bSelectTargetsInArea)
	{
		CompleteTask(TargetingHandle);
		return;	
	}

	bool bSkipCallToCompleteTask = false;
	
	AActor* CurrentTargetActor = ICombatTargetManagerInterface::Execute_GetCombatTarget(TargetManager);
	if (IsValidCombatTarget(SourceActor, CurrentTargetActor))
	{
		bool AddSourceActor = true;
	
		FTargetingDefaultResultsSet& Results = FTargetingDefaultResultsSet::FindOrAdd(TargetingHandle);
		for (const FTargetingDefaultResultData& ResultData : Results.TargetResults)
		{
			if (ResultData.HitResult.GetActor() == CurrentTargetActor)
			{
				// The Target Actor was already added to the context, probably from another selection task.
				AddSourceActor = false;
				break;
			}
		}

		if (AddSourceActor)
		{
			FTargetingDefaultResultData* ResultData = new(Results.TargetResults) FTargetingDefaultResultData();
			ResultData->HitResult.HitObjectHandle = FActorInstanceHandle(CurrentTargetActor);
			ResultData->HitResult.Location = CurrentTargetActor->GetActorLocation() + Offset;
			ResultData->HitResult.Distance = 0.0f;
			ResultData->HitResult.Time = 0.f;

			#if ENABLE_DRAW_DEBUG
			AddTargetActorDebugString(TargetingHandle, SourceContext->SourceActor);
			#endif
		}
	}
	else if (bSelectTargetsInArea)
	{
		// Allow the super class to execute. It will perform the AOE check.
		// No need to complete the task here. The call to "Super" will do it.
		//
		COMBAT_LOG(Verbose, "Current target invalid; falling back to AOE target selection.");
		bSkipCallToCompleteTask = true;
		Super::Execute(TargetingHandle);
	}

	// Complete the task if we are meant to do so.
	if (!bSkipCallToCompleteTask)
	{
		CompleteTask(TargetingHandle);
	}
}

bool UTargetingSelectionTask_CurrentTarget::IsValidCombatTarget_Implementation(const AActor* Source, const AActor* Target) const
{
	return IsValid(Target)
		&& IsTargetAlive(Target)
		&& CheckFacingAngle(Source, Target)
		&& CheckDistance(Source, Target);
}

bool UTargetingSelectionTask_CurrentTarget::IsTargetAlive(const AActor* Target)
{
	if (!IsValid(Target))
	{
		return false;
	}

	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(Target);
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		// No Damage Manager, consider a dead target, so others can be selected.
		return false;
	}

	return !ICombatDamageManagerInterface::Execute_IsDead(DamageManager);
}

bool UTargetingSelectionTask_CurrentTarget::CheckFacingAngle(const AActor* Source, const AActor* Target) const
{
	if (!IsValid(Source) || !IsValid(Target))
	{
		return false;
	}

	if (!bUsesFacingAngle)
	{
		// Not checking for facing angle. If the target is valid, then we're good.
		return true;	
	}
	
	const FVector SourceForward = Source->GetActorForwardVector();
	const FVector SourceToTarget = (Target->GetActorLocation() - Source->GetActorLocation()).GetSafeNormal();

	const float Dot = SourceForward.Dot(SourceToTarget);
	const float Angle = FMath::RadiansToDegrees(FMath::Acos(Dot));

	return Angle <= FacingAngleThreshold;
}

bool UTargetingSelectionTask_CurrentTarget::CheckDistance(const AActor* Source, const AActor* Target) const
{
	if (!IsValid(Source) || !IsValid(Target))
	{
		return false;
	}

	if (!bUsesMaximumDistance)
	{
		// Not checking for distance. If the target is valid, then we're good.
		return true;	
	}

	const FVector SourceLocation = Source->GetActorLocation();
	const FVector TargetLocation = Target->GetActorLocation();

	const float Distance = FVector::Dist(SourceLocation, TargetLocation);
	return Distance <= MaximumDistanceForTargetLock;
}

void UTargetingSelectionTask_CurrentTarget::CompleteTask(const FTargetingRequestHandle& TargetingHandle, const ETargetingTaskAsyncState Result) const
{
	SetTaskAsyncState(TargetingHandle, Result);
}

UActorComponent* UTargetingSelectionTask_CurrentTarget::GetTargetManager(const AActor* Source)
{
	const AActor* TargetManagerOwner = Source;
	if (Source->Implements<UCombatProjectileInterface>())
	{
		// We need to get the target manager from the projectile's instigator.
		TargetManagerOwner = Source->GetInstigator();
	}

	return UNinjaCombatFunctionLibrary::GetTargetManagerComponent(TargetManagerOwner);
}

#if ENABLE_DRAW_DEBUG
void UTargetingSelectionTask_CurrentTarget::DrawDebug(UTargetingSubsystem* TargetingSubsystem,
	FTargetingDebugInfo& Info, const FTargetingRequestHandle& TargetingHandle, const float XOffset, const float YOffset,
	const int32 MinTextRowsToAdvance) const
{
#if WITH_EDITORONLY_DATA
	if (UTargetingSubsystem::IsTargetingDebugEnabled())
	{
		FTargetingDebugData& DebugData = FTargetingDebugData::FindOrAdd(TargetingHandle);
		const FString& ScratchPadString = DebugData.DebugScratchPadStrings.FindOrAdd(GetNameSafe(this));
		if (!ScratchPadString.IsEmpty())
		{
			if (Info.Canvas)
			{
				Info.Canvas->SetDrawColor(FColor::Yellow);
			}

			const FString TaskString = FString::Printf(TEXT(": %s"), *ScratchPadString);
			TargetingSubsystem->DebugLine(Info, TaskString, XOffset, YOffset, MinTextRowsToAdvance);
		}
	}
#endif
}

void UTargetingSelectionTask_CurrentTarget::AddTargetActorDebugString(const FTargetingRequestHandle& TargetingHandle, const AActor* TargetActor) const
{
#if WITH_EDITORONLY_DATA
	if (TargetActor && UTargetingSubsystem::IsTargetingDebugEnabled())
	{
		FTargetingDebugData& DebugData = FTargetingDebugData::FindOrAdd(TargetingHandle);
		FString& ScratchPadString = DebugData.DebugScratchPadStrings.FindOrAdd(GetNameSafe(this));
		ScratchPadString = FString::Printf(TEXT("%s"), *GetNameSafe(TargetActor));
	}
#endif 	
}

void UTargetingSelectionTask_CurrentTarget::ResetSourceActorDebugString(const FTargetingRequestHandle& TargetingHandle) const
{
#if WITH_EDITORONLY_DATA
	FTargetingDebugData& DebugData = FTargetingDebugData::FindOrAdd(TargetingHandle);
	FString& ScratchPadString = DebugData.DebugScratchPadStrings.FindOrAdd(GetNameSafe(this));
	ScratchPadString.Reset();
#endif	
}

#endif
