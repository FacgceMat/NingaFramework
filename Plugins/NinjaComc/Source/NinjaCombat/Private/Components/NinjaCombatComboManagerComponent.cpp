// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatComboManagerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "StateTree.h"
#include "StateTreeExecutionContext.h"
#include "TimerManager.h"
#include "GameFramework/Pawn.h"
#include "Engine/World.h"
#include "Net/UnrealNetwork.h"

#if COMBAT_HIGHER_THAN_UE_5_3
#include "AbilitySystem/Combo/NinjaCombatComboComponentSchema.h"
#endif

UNinjaCombatComboManagerComponent::UNinjaCombatComboManagerComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bStartLogicAutomatically = false;
	bInComboWindow = false;
	bUpdateOnEveryTarget = false;
	bChangedStateDuringThisWindow = false;
	TargetCount = 0;
	ComboCount = 0;
	LastAdvanceTime = -1.f;
	ActiveWindowRequestId = INDEX_NONE;
	RequiredIntervalToAdvance = 0.25f;
	SetIsReplicatedByDefault(true);
}

void UNinjaCombatComboManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(ThisClass, ComboCount);
	DOREPLIFETIME(ThisClass, TargetCount);
	DOREPLIFETIME_CONDITION(ThisClass, bInComboWindow, COND_SkipOwner);
}

void UNinjaCombatComboManagerComponent::BeginPlay()
{
	Super::BeginPlay();
	OnStateTreeRunStatusChanged.AddUniqueDynamic(this, &ThisClass::HandleTreeStatusChanged);
}

void UNinjaCombatComboManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearAllTimersForObject(this);
	}
	
	OnStateTreeRunStatusChanged.RemoveAll(this);
	Super::EndPlay(EndPlayReason);
}

void UNinjaCombatComboManagerComponent::OpenComboWindow_Implementation(const FCombatComboWindowRequest& Request)
{
	const UObject* Source = Request.Source;
	if (!IsValid(Source) || !HasAuthorityOrIsLocallyControlled())
	{
		return;
	}

	if (ActiveWindowRequestId == Request.RequestId)
	{
		return;
	}

	bChangedStateDuringThisWindow = false;
	ActiveWindowSource = Source;
	ActiveWindowRequestId = Request.RequestId;

	const bool bWasInComboWindow = bInComboWindow;
	bInComboWindow = true;

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ComboWindowTimerHandle);
		ComboWindowTimerHandle.Invalidate();

		if (Request.ShouldUseFallback())
		{
			const FTimerDelegate TimerDelegate = FTimerDelegate::CreateUObject(this, &ThisClass::CloseComboWindowFromFallback);
			World->GetTimerManager().SetTimer(ComboWindowTimerHandle, TimerDelegate, Request.Duration, false);
		}
	}

	if (!bWasInComboWindow)
	{
		OnRep_InComboWindow(bWasInComboWindow);
	}
}

void UNinjaCombatComboManagerComponent::CloseComboWindow_Implementation()
{
	if (Execute_InComboWindow(this) && HasAuthorityOrIsLocallyControlled())
	{
		const bool bWasInComboWindow = bInComboWindow;
		bInComboWindow = false;
		OnRep_InComboWindow(bWasInComboWindow);

		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(ComboWindowTimerHandle);
		}

		ComboWindowTimerHandle.Invalidate();
	}
	
	ActiveWindowSource.Reset();
	ActiveWindowRequestId = INDEX_NONE;
}

void UNinjaCombatComboManagerComponent::SetComboCount_Implementation(const int32 NewComboCount)
{
	if (!HasAuthority() || NewComboCount < 0)
	{
		return;
	}
	
	const int32 PreviousComboCount = ComboCount;
	ComboCount = NewComboCount;
	OnRep_ComboCount(PreviousComboCount);
}

void UNinjaCombatComboManagerComponent::StartCombo_Implementation(UStateTree* NewComboTree)
{
	check(IsValid(NewComboTree));

	if (!HasAuthority())
	{
		return;
	}
	
	Execute_ResetCombo(this, false);
	StateTreeRef.SetStateTree(NewComboTree);

#if COMBAT_FOR_UE_5_6_OR_HIGHER
	if (!HasValidStateTreeReference().HasError())
	{
		StartLogic();
	}
#elif ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION < 6
	StartLogic();
#endif
}

bool UNinjaCombatComboManagerComponent::CanAdvanceCombo(const FGameplayTag& ComboEventTag) const
{
	if (!ComboEventTag.IsValid())
	{
		COMBAT_LOG_COMBO(Warning, "Invalid Combo Event Tag received. Cannot advance combo.");
		return false;
	}

	if (bChangedStateDuringThisWindow)
	{
		COMBAT_LOG_COMBO(Verbose, "Blocked advancing combo, since a change already happened during this window.");
		return false;
	}

	if (!Execute_InComboWindow(this))
	{
		COMBAT_LOG_COMBO(Verbose, "Attempt to advance the combo outside a combo window.");
		return false;
	}

	const UWorld* World = GetWorld();
	if (IsValid(World) && RequiredIntervalToAdvance > 0.f && LastAdvanceTime >= 0.f)
	{
		const float ElapsedTime = World->GetTimeSeconds() - LastAdvanceTime;
		if (ElapsedTime < RequiredIntervalToAdvance)
		{
			COMBAT_LOG_COMBO(Verbose, "Blocked advancing combo, since the minimum interval has not elapsed yet.");
			return false;
		}
	}

	return true;
}

void UNinjaCombatComboManagerComponent::AdvanceCombo_Implementation(const FGameplayTag ComboEventTag)
{
	if (!CanAdvanceCombo(ComboEventTag))
	{
		return;
	}

	if (!HasAuthority())
	{
		return;
	}

	COMBAT_LOG_COMBO(Verbose, "Event %s will advance combo at count %d, on %s.",
		*ComboEventTag.ToString(), ComboCount,
		HasAuthority() ? TEXT("auth") : IsLocallyControlled() ? TEXT("local player (?)") : TEXT("simulated (!)"));
	
	bChangedStateDuringThisWindow = true;

	if (const UWorld* World = GetWorld())
	{
		LastAdvanceTime = World->GetTimeSeconds();
	}
	
	SendStateTreeEvent(ComboEventTag);
	Execute_CloseComboWindow(this);
}

void UNinjaCombatComboManagerComponent::RegisterTargetFromCurrentAttack_Implementation(const AActor* Target)
{
	if (!HasAuthority() || !IsValid(Target))
	{
		return;
	}

	// This value should be updated if the manager is configured to update on every
	// target, OR if it is not, and the current value is zero, so it has to change to 1.
	//
	const bool bShouldUpdate = bUpdateOnEveryTarget || TargetCount == 0;
	if (bShouldUpdate)
	{
		const int32 PreviousTargetCount = TargetCount;
		TargetCount++;
		OnRep_TargetCount(PreviousTargetCount);
	}
}

void UNinjaCombatComboManagerComponent::ResetTargetCount_Implementation()
{
	if (!HasAuthority() || TargetCount == 0)
	{
		return;
	}
	
	const int32 PreviousTargetCount = TargetCount;
	TargetCount = 0;
	OnRep_TargetCount(PreviousTargetCount);
}

void UNinjaCombatComboManagerComponent::ResetCombo_Implementation(const bool bWasInterrupted)
{
	if (IsRunning())
	{
		const static FString Reason = TEXT("Resetting the Combo.");
		StopLogic(Reason);
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(ComboWindowTimerHandle);
	}

	ComboWindowTimerHandle.Invalidate();
	
	if (HasAuthority())
	{
		const int32 PreviousComboCount = ComboCount;
		const int32 PreviousTargetCount = TargetCount;
		ComboCount = 0;
		TargetCount = 0;
		OnRep_ComboCount(PreviousComboCount);
		OnRep_TargetCount(PreviousTargetCount);
	}
	
	if (HasAuthorityOrIsLocallyControlled())
	{
		const bool bWasComboWindow = bInComboWindow;
		bInComboWindow = false;
		OnRep_InComboWindow(bWasComboWindow);
	}

	ActiveWindowSource.Reset();
	ActiveWindowRequestId = INDEX_NONE;
	bChangedStateDuringThisWindow = false;
	LastAdvanceTime = -1.f;
	
	if (bWasInterrupted)
	{
		OnComboFinished.Broadcast(this, false);
	}
}

void UNinjaCombatComboManagerComponent::HandleTreeStatusChanged(const EStateTreeRunStatus StateTreeRunStatus)
{
	if (IsFinished(StateTreeRunStatus))
	{
		const bool bSucceeded = StateTreeRunStatus == EStateTreeRunStatus::Succeeded;
		OnComboFinished.Broadcast(this, bSucceeded);	
		Execute_ResetCombo(this, false);
	}
}

bool UNinjaCombatComboManagerComponent::HasAuthority() const
{
	const AActor* Owner = GetOwner();
	return Owner && Owner->HasAuthority();
}

bool UNinjaCombatComboManagerComponent::IsLocallyControlled() const
{
	const APawn* OwnerPawn = Cast<APawn>(GetOwner());
	return OwnerPawn && OwnerPawn->IsLocallyControlled();
}

bool UNinjaCombatComboManagerComponent::HasAuthorityOrIsLocallyControlled() const
{
	return HasAuthority() || IsLocallyControlled();
}

void UNinjaCombatComboManagerComponent::CloseComboWindowFromFallback()
{
	Execute_CloseComboWindow(this);
}

void UNinjaCombatComboManagerComponent::SynchronizeLooseComboWindowTag() const
{
	UAbilitySystemComponent* AbilitySystem = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(GetOwner());
	if (!IsValid(AbilitySystem))
	{
		return;
	}

	const FGameplayTag ComboWindowTag = Tag_Combat_State_ComboWindow;
	
	const bool bShouldAddTag = Execute_InComboWindow(this) && !AbilitySystem->HasMatchingGameplayTag(ComboWindowTag); 
	if (bShouldAddTag)
	{
		AbilitySystem->AddLooseGameplayTag(ComboWindowTag);
		return;
	}
	
	const bool bShouldRemoveTag = !Execute_InComboWindow(this) && AbilitySystem->HasMatchingGameplayTag(ComboWindowTag);
	if (bShouldRemoveTag)
	{
		AbilitySystem->RemoveLooseGameplayTag(ComboWindowTag);
	}
}

bool UNinjaCombatComboManagerComponent::IsFinished(const EStateTreeRunStatus& StateTreeRunStatus)
{
	return StateTreeRunStatus == EStateTreeRunStatus::Failed || StateTreeRunStatus == EStateTreeRunStatus::Succeeded;
}

void UNinjaCombatComboManagerComponent::OnRep_InComboWindow(bool bWasInComboWindow)
{
	COMBAT_LOG_ARGS(Verbose, "Combo window is %s for %s", 
		bInComboWindow ? TEXT("open") : TEXT("closed"),
		HasAuthority() ? TEXT("auth") : IsLocallyControlled() ? TEXT("local player (?)") : TEXT("simulated (!)"));

	SynchronizeLooseComboWindowTag();
	
	OnComboWindowChanged.Broadcast(this, bInComboWindow);
	DynamicComboWindowChanged.Broadcast(this, bInComboWindow);
}

void UNinjaCombatComboManagerComponent::OnRep_TargetCount(int32 PreviousTargetCount)
{
	COMBAT_LOG_COMBO(Verbose, "Target count is %d.", TargetCount);
	OnTargetCountChanged.Broadcast(this, TargetCount);
}

void UNinjaCombatComboManagerComponent::OnRep_ComboCount(int32 PreviousComboCount)
{
	COMBAT_LOG_COMBO(Verbose, "Combo count is %d. Blocking state changes.", ComboCount);
	OnComboCountChanged.Broadcast(this, ComboCount);
}

#if COMBAT_FOR_UE_5_4_OR_HIGHER
TSubclassOf<UStateTreeSchema> UNinjaCombatComboManagerComponent::GetSchema() const
{
	return UNinjaCombatComboComponentSchema::StaticClass();
}

bool UNinjaCombatComboManagerComponent::CollectExternalData(const FStateTreeExecutionContext& Context, const UStateTree* StateTree,
	const TArrayView<const FStateTreeExternalDataDesc> Data, const TArrayView<FStateTreeDataView> OutDataViews) const
{
	return UNinjaCombatComboComponentSchema::CollectExternalData(Context, StateTree, Data, OutDataViews);
}

bool UNinjaCombatComboManagerComponent::SetContextRequirements(FStateTreeExecutionContext& Context, const bool bLogErrors)
{
	Context.SetCollectExternalDataCallback(FOnCollectStateTreeExternalData::CreateUObject(this, &UNinjaCombatComboManagerComponent::CollectExternalData));
	return UNinjaCombatComboComponentSchema::SetContextRequirements(*this, Context, bLogErrors);
}
#endif

#if COMBAT_FOR_UE_5_6_OR_HIGHER
void UNinjaCombatComboManagerComponent::ValidateStateTreeReference()
{
	// Only validate the State Tree if we actually have a State Tree.
	//
	// Since our tree might be set dynamically, we don't want this function to run without a
	// State Tree Reference which, by default, happens during the component initialization.
	//
	if (StateTreeRef.IsValid())
	{
		Super::ValidateStateTreeReference();
	}
}
#endif

void UNinjaCombatComboManagerComponent::BindToComboWindowChangedDelegate_Implementation(const FComboWindowChangedDelegate& Delegate)
{
	DynamicComboWindowChanged.AddUnique(Delegate);
}

void UNinjaCombatComboManagerComponent::BindToTargetCountChangedDelegate_Implementation(const FComboTargetCountChangedDelegate& Delegate)
{
	OnTargetCountChanged.AddUnique(Delegate);
}

void UNinjaCombatComboManagerComponent::BindToComboCountChangedDelegate_Implementation(const FComboCountChangedDelegate& Delegate)
{
	OnComboCountChanged.AddUnique(Delegate);
}

void UNinjaCombatComboManagerComponent::BindToComboFinishedDelegate_Implementation(const FComboFinishedDelegate& Delegate)
{
	OnComboFinished.AddUnique(Delegate);
}

void UNinjaCombatComboManagerComponent::UnbindFromComboWindowChangedDelegate_Implementation(const UObject* Source)
{
	DynamicComboWindowChanged.RemoveAll(Source);
}

void UNinjaCombatComboManagerComponent::UnbindFromComboTargetCountDelegate_Implementation(const UObject* Source)
{
	OnTargetCountChanged.RemoveAll(Source);
}

void UNinjaCombatComboManagerComponent::UnbindFromComboCountChangedDelegate_Implementation(const UObject* Source)
{
	OnComboCountChanged.RemoveAll(Source);
}

void UNinjaCombatComboManagerComponent::UnbindFromComboFinishedDelegate_Implementation(const UObject* Source)
{
	OnComboFinished.RemoveAll(Source);
}