// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_Cast.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "Abilities/Tasks/AbilityTask_WaitTargetData.h"
#include "AbilitySystem/Effects/CombatEffect_WaitingForConfirmation.h"
#include "AbilitySystem/Tasks/AbilityTask_SpawnCast.h"
#include "AbilitySystem/Tasks/AbilityTask_WaitTargetDataWithActorCallback.h"
#include "AbilityTasks/AbilityTask_PerformTargeting.h"
#include "GameFramework/NinjaCombatCastRequest.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/CombatCastInterface.h"
#include "TargetingSystem/TargetingPreset.h"
#include "TargetingSystem/TargetingSubsystem.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UCombatAbility_Cast::UCombatAbility_Cast(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	CastTrigger = ECombatCastTrigger::AbilityActivation;
	Targeting = ECombatCastTargeting::TargetingSystem;
	CommitTime = ECombatCastCommitTime::AbilityActivates;

	bPerformAsyncTargeting = true;
	bHasCachedCastConfiguration = false;
	CastEffectLevel = 1.f;
	ActivationDelay = 2.f;
	CastEffectClass = nullptr;
	TargetingPreset = nullptr;
	CastActorClass = nullptr;
	TargetingActorClass = nullptr;
	ConfirmationType = EGameplayTargetingConfirmation::UserConfirmed;
	SectionWhenConfirmed = TEXT("Confirmed");
	SectionWhenCancelled = TEXT("Cancelled");
	ConfirmationStateEffectClass = UCombatEffect_WaitingForConfirmation::StaticClass();

	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_Cast);
	SetInitialTags(InitialTags);
	
	ActivationBlockedTags.AddTag(Tag_Combat_State_Staggered);
	ActivationBlockedTags.AddTag(Tag_Combat_State_Dead);
}

FTransform UCombatAbility_Cast::GetTargetingSourceTransform_Implementation() const
{
	const FGameplayAbilityTargetingLocationInfo StartLocation = CreateTargetingSource();
	return StartLocation.GetTargetingTransform();
}

FGameplayAbilityTargetingLocationInfo UCombatAbility_Cast::CreateTargetingSource_Implementation() const
{
	FGameplayAbilityTargetingLocationInfo StartLocation = FGameplayAbilityTargetingLocationInfo();
	StartLocation.LocationType = EGameplayAbilityTargetingLocationType::ActorTransform;
	StartLocation.SourceAbility = const_cast<UCombatAbility_Cast*>(this);
	StartLocation.SourceActor = GetAvatarActorFromActorInfo();
	return StartLocation;
}

void UCombatAbility_Cast::OnAvatarSet(const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilitySpec& Spec)
{
	Super::OnAvatarSet(ActorInfo, Spec);
	ClearCachedCastConfiguration();
}

bool UCombatAbility_Cast::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	const bool bDelayedTargetingSupported =
		CastTrigger != ECombatCastTrigger::Delayed ||
		Targeting == ECombatCastTargeting::TargetingSystem ||
		Targeting == ECombatCastTargeting::SpawnActor;

	if (!bDelayedTargetingSupported)
	{
		COMBAT_LOG_ARGS(Warning,
			"Cast Ability %s will not activate because Delayed trigger only supports TargetingSystem or SpawnActor.",
			*GetNameSafe(this));
	}

	const bool bHasActiveInteractiveState = IsValid(WaitTargetConfirmationTask) || IsValid(WaitDelayTask);
	if (bHasActiveInteractiveState)
	{
		COMBAT_LOG_ARGS(Verbose,
			"Cast Ability %s will not activate because it is still waiting on an active interactive state.",
			*GetNameSafe(this));
	}

	const bool bHasCorrectSetup =
		(Targeting == ECombatCastTargeting::TargetingSystem && IsValid(GetTargetingPreset())) ||
		(Targeting == ECombatCastTargeting::SpawnActor && IsValid(GetCastActorClass())) ||
		(Targeting == ECombatCastTargeting::WaitForConfirmation && IsValid(GetTargetingActorClass())) ||
		(Targeting == ECombatCastTargeting::WaitForConfirmationAndSpawnActor && IsValid(GetTargetingActorClass()) && IsValid(GetCastActorClass()));

	if (!bHasCorrectSetup)
	{
		COMBAT_LOG_ARGS(Warning,
			"Cast Ability %s will not activate because its targeting setup is incomplete.",
			*GetNameSafe(this));
	}

	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)
		&& bDelayedTargetingSupported
		&& !bHasActiveInteractiveState
		&& bHasCorrectSetup;
}

void UCombatAbility_Cast::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	CacheResolvedCastConfiguration();
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	switch (CastTrigger)
	{
		case ECombatCastTrigger::AbilityActivation:
			StartCast();
			break;
		case ECombatCastTrigger::GameplayEvent:
			CastEventTask = InitializeEventTask(Tag_Combat_Event_Cast);
			CastEventTask->ReadyForActivation();
			break;
		case ECombatCastTrigger::Delayed:
			WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, ActivationDelay);
			WaitDelayTask->OnFinish.AddUniqueDynamic(this, &ThisClass::HandleDelayFinished);
			WaitDelayTask->ReadyForActivation();
			break;
	}
}

void UCombatAbility_Cast::HandleDelayFinished_Implementation()
{
	if (IsActive())
	{
		StartCast();
	}
}

void UCombatAbility_Cast::HandleEventReceived_Implementation(const FGameplayEventData Payload)
{
	Super::HandleEventReceived_Implementation(Payload);

	if (Payload.EventTag == Tag_Combat_Event_Cast)
	{
		StartCastWithPayload(Payload);
	}
}

void UCombatAbility_Cast::ModifyActor_Implementation(AGameplayAbilityTargetActor* TargetActor)
{
	const FTransform ActorTransform = GetTargetingSourceTransform();
	TargetActor->SetActorTransform(ActorTransform);
}

UNinjaCombatCastRequest* UCombatAbility_Cast::GetRequestFromPayload(const FGameplayEventData& Payload) const
{
	const UNinjaCombatCastRequest* Request = Cast<UNinjaCombatCastRequest>(Payload.OptionalObject);
	if (!IsValid(Request))
	{
		Request = Cast<UNinjaCombatCastRequest>(Payload.OptionalObject2);
	}

	if (IsValid(Request))
	{
		UNinjaCombatCastRequest* NonConstRequest = const_cast<UNinjaCombatCastRequest*>(Request);
		NonConstRequest->ReinforceCastClass(GetCachedCastActorClass());
		return NonConstRequest;
	}
	
	return nullptr;
}

UNinjaCombatCastRequest* UCombatAbility_Cast::CreateDefaultRequest() const
{
	AActor* CastOwner = GetAvatarActorFromActorInfo();
	APawn* Instigator = Cast<APawn>(CastOwner);
	
	UNinjaCombatCastRequest* CastRequest = UNinjaCombatCastRequest::NewInstance(UNinjaCombatCastRequest::StaticClass(), this, CastOwner, Instigator, GetCachedCastActorClass());
	CastRequest->SetCastTransform(GetTargetingSourceTransform());
	return CastRequest;
}

bool UCombatAbility_Cast::ShouldCommitAbilityBeforePlayingAnimation() const
{
	return CommitTime == ECombatCastCommitTime::AbilityActivates;
}

void UCombatAbility_Cast::ApplySuccessfulCastEffectToOwner()
{
	const TSubclassOf<UGameplayEffect> ResolvedSuccessfulCastEffectClass = GetCachedSuccessfulCastEffectClass();
	if (!IsValid(ResolvedSuccessfulCastEffectClass))
	{
		return;
	}

	RemoveSuccessfulCastEffect();

	const FActiveGameplayEffectHandle& Handle = BP_ApplyGameplayEffectToOwner(ResolvedSuccessfulCastEffectClass);
	if (Handle.IsValid() && Handle.WasSuccessfullyApplied())
	{
		SuccessfulCastGameplayEffectHandle = Handle;
		if (bEnableDebug)
		{
			const FString DebugMessage = FString::Printf(TEXT("Cast Ability applied successful cast effect %s to owner."), *GetNameSafe(ResolvedSuccessfulCastEffectClass));
			AddDebugMessage(DebugMessage);
		}
	}
}

void UCombatAbility_Cast::RemoveSuccessfulCastEffect()
{
	if (SuccessfulCastGameplayEffectHandle.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(SuccessfulCastGameplayEffectHandle);
		SuccessfulCastGameplayEffectHandle.Invalidate();
	}
}

void UCombatAbility_Cast::StartCast()
{
	FGameplayEventData DefaultPayload;

	if (Targeting == ECombatCastTargeting::SpawnActor)
	{
		UNinjaCombatCastRequest* CastRequest = CreateDefaultRequest();
		DefaultPayload.OptionalObject = CastRequest;
	}
	
	StartCastWithPayload(DefaultPayload);
}

void UCombatAbility_Cast::StartCastWithPayload(const FGameplayEventData& Payload)
{
	if (CommitTime == ECombatCastCommitTime::CastStarts && !K2_CommitAbility())
	{
		PendingCastRequest = nullptr;
		K2_CancelAbility();
		return;
	}
	
	PendingCastRequest = GetRequestFromPayload(Payload);
	
	switch (Targeting)
	{
		case ECombatCastTargeting::TargetingSystem:
		{
			ApplySuccessfulCastEffectToOwner();
			CollectTargetsFromTargetingSystem();
			break;	
		}
		case ECombatCastTargeting::SpawnActor:
		{
			SpawnCastActor(PendingCastRequest);
			PendingCastRequest = nullptr;
			break;
		}
		case ECombatCastTargeting::WaitForConfirmation:
		case ECombatCastTargeting::WaitForConfirmationAndSpawnActor:
		{
			SpawnTargetingActorAndWaitConfirmation();
			break;	
		}
	}
}

void UCombatAbility_Cast::CollectTargetsFromTargetingSystem()
{
	UTargetingPreset* ResolvedTargetingPreset = GetCachedTargetingPreset();
	if (ensure(IsValid(ResolvedTargetingPreset)))
	{
		TargetingTask = UAbilityTask_PerformTargeting::PerformTargetingRequest(this, ResolvedTargetingPreset, bPerformAsyncTargeting);
		TargetingTask->OnTargetReady.AddUniqueDynamic(this, &ThisClass::HandleTargetsReady);
		TargetingTask->ReadyForActivation();	
	}
}

void UCombatAbility_Cast::SpawnCastActor(UNinjaCombatCastRequest* CastRequest)
{
	if (!IsValid(CastRequest))
	{
		CastRequest = CreateDefaultRequest();
		checkf(IsValid(CastRequest), TEXT("Unable to create a default Cast Request."));
	}

	if (!GetAvatarActorFromActorInfo()->HasAuthority())
	{
		return;
	}
	
	const TSubclassOf<AActor> ResolvedCastActorClass = GetCachedCastActorClass();
	if (IsValid(ResolvedCastActorClass) && ensure(ResolvedCastActorClass->ImplementsInterface(UCombatCastInterface::StaticClass())))
	{
		CastRequest->ReinforceCastClass(ResolvedCastActorClass);
		if (IsValid(SpawnCastTask))
		{
			SpawnCastTask->AddCastRequest(CastRequest);
		}
		else
		{
			SpawnCastTask = UAbilityTask_SpawnCast::CreateTask(this, ResolvedCastActorClass, bEnableDebug);
			SpawnCastTask->OnCastReady.AddUniqueDynamic(this, &ThisClass::HandleCastActorReady);
			SpawnCastTask->OnCastFinished.AddUniqueDynamic(this, &ThisClass::HandleCastActorSpawned);
			SpawnCastTask->AddCastRequest(CastRequest);
			SpawnCastTask->ReadyForActivation();	
		}
	}
}

void UCombatAbility_Cast::SpawnTargetingActorAndWaitConfirmation()
{
	const TSubclassOf<AGameplayAbilityTargetActor> ResolvedTargetingActorClass = GetCachedTargetingActorClass();
	if (IsValid(ResolvedTargetingActorClass))
	{
		WaitTargetConfirmationTask = UAbilityTask_WaitTargetDataWithActorCallback::WaitTargetDataWithCallback(
			this,
			ConfirmationType,
			ResolvedTargetingActorClass);

		if (ensure(IsValid(WaitTargetConfirmationTask)))
		{
			WaitTargetConfirmationTask->ValidData.AddDynamic(this, &ThisClass::HandleTargetDataConfirmed);
			WaitTargetConfirmationTask->Cancelled.AddDynamic(this, &ThisClass::HandleTargetDataCancelled);
		
			ApplyConfirmationEffect();
			WaitTargetConfirmationTask->ReadyForActivation();	
		}
	}
}

void UCombatAbility_Cast::ApplyConfirmationEffect()
{
	const TSubclassOf<UCombatEffect_WaitingForConfirmation> ResolvedConfirmationStateEffectClass = GetCachedConfirmationStateEffectClass();
	if (ResolvedConfirmationStateEffectClass)
	{
		RemoveConfirmationEffect();
		
		const FActiveGameplayEffectHandle& Handle = BP_ApplyGameplayEffectToOwner(ResolvedConfirmationStateEffectClass);
		if (Handle.IsValid() && Handle.WasSuccessfullyApplied())
		{
			ConfirmationGameplayEffectHandle = Handle;
		}
	}
}

void UCombatAbility_Cast::HandleTargetsReady_Implementation(const FTargetingRequestHandle TargetingRequestHandle)
{
	const UTargetingSubsystem* TargetingSubsystem = UTargetingSubsystem::Get(GetWorld());
	if (!ensure(IsValid(TargetingSubsystem)))
	{
		return;
	}

	TArray<AActor*> TargetsFound;
	TargetingSubsystem->GetTargetingResultsActors(TargetingRequestHandle, TargetsFound);
	
	CastToTargets(TargetsFound);
}

void UCombatAbility_Cast::HandleCastActorReady_Implementation(const UNinjaCombatCastRequest* OriginalRequest, AActor* SpawnedActor)
{
	if (!IsValid(OriginalRequest) || !IsValid(SpawnedActor))
	{
		return;
	}
	
	if (SpawnedActor->Implements<UCombatCastInterface>())
	{
		ICombatCastInterface::Execute_SetCastOwner(SpawnedActor, OriginalRequest->GetRequestOwner());

		const TSubclassOf<UGameplayEffect> ResolvedCastEffectClass = GetCachedCastEffectClass();
		if (IsValid(ResolvedCastEffectClass))
		{
			FGameplayEffectSpecHandle TargetEffectSpecHandle = MakeOutgoingGameplayEffectSpec(ResolvedCastEffectClass, GetCachedCastEffectLevel());
			TargetEffectSpecHandle.Data.Get()->GetContext().AddInstigator(GetAvatarActorFromActorInfo(), GetAvatarActorFromActorInfo());

			TMap<FGameplayTag, float> Magnitudes;
			ApplyCastMagnitudes(SpawnedActor, TargetEffectSpecHandle, Magnitudes);
			ICombatCastInterface::Execute_SetGameplayEffectHandle(SpawnedActor, TargetEffectSpecHandle);	
		}
	}
}

void UCombatAbility_Cast::HandleCastActorSpawned_Implementation(const UNinjaCombatCastRequest* OriginalRequest, AActor* SpawnedActor)
{
	ApplySuccessfulCastEffectToOwner();

	// Nothing else by default. Once the spawn/activation happens, the cast will start automatically.
	//
	// Other abilities can override this as needed, if they want to react to the precise moment
	// where the Cast Actor was spawned/activated.
}

void UCombatAbility_Cast::HandleTargetDataConfirmed_Implementation(const FGameplayAbilityTargetDataHandle& Data)
{
	RemoveConfirmationEffect();
	ApplySuccessfulCastEffectToOwner();
	
	if (Targeting == ECombatCastTargeting::WaitForConfirmation)
	{
		const TSubclassOf<UGameplayEffect> ResolvedCastEffectClass = GetCachedCastEffectClass();
		if (IsValid(ResolvedCastEffectClass))
		{
			const FGameplayEffectSpecHandle SpecHandle = MakeOutgoingGameplayEffectSpec(ResolvedCastEffectClass, GetCachedCastEffectLevel());
			ApplyEffectToTargets(Data, SpecHandle);
		}

		PendingCastRequest = nullptr;
	}
	else if (Targeting == ECombatCastTargeting::WaitForConfirmationAndSpawnActor)
	{
		if (CommitTime == ECombatCastCommitTime::TargetsAcquired && !K2_CommitAbility())
		{
			PendingCastRequest = nullptr;
			return;
		}

		static constexpr int32 DataIdx = 0;
		const FHitResult& HitResult = UAbilitySystemBlueprintLibrary::GetHitResultFromTargetData(Data, DataIdx);

		UNinjaCombatCastRequest* CastRequest = PendingCastRequest;
		if (!IsValid(CastRequest))
		{
			CastRequest = CreateDefaultRequest();
		}

		checkf(IsValid(CastRequest), TEXT("Unable to create a Cast Request after target confirmation."));

		const FTransform CastTransform = FTransform(HitResult.Location);
		CastRequest->SetCastTransform(CastTransform);

		SpawnCastActor(CastRequest);
		PendingCastRequest = nullptr;
	}

	if (HasSection(SectionWhenConfirmed))
	{
		MoveToSection(SectionWhenConfirmed);
	}
	else
	{
		K2_EndAbility();	
	}
}

void UCombatAbility_Cast::HandleTargetDataCancelled_Implementation(const FGameplayAbilityTargetDataHandle& Data)
{
	RemoveConfirmationEffect();
	RemoveSuccessfulCastEffect();
	PendingCastRequest = nullptr;
	
	if (HasSection(SectionWhenCancelled))
	{
		MoveToSection(SectionWhenCancelled);
	}
	else
	{
		K2_CancelAbility();	
	}
}

void UCombatAbility_Cast::RemoveConfirmationEffect()
{
	if (ConfirmationGameplayEffectHandle.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(ConfirmationGameplayEffectHandle);
		ConfirmationGameplayEffectHandle.Invalidate();
	}
}

void UCombatAbility_Cast::CastToTargets_Implementation(const TArray<AActor*>& TargetsFound)
{
	const TSubclassOf<UGameplayEffect> ResolvedCastEffectClass = GetCachedCastEffectClass();

	check(IsValid(ResolvedCastEffectClass));
		
	const int32 TargetCount = TargetsFound.Num(); 
	if (TargetCount == 0)
	{
		return;
	}
	
	TArray<TWeakObjectPtr<AActor>> WeakTargetsFound;
	WeakTargetsFound.Reserve(TargetsFound.Num());
	for (AActor* TargetFound : TargetsFound)
	{
		WeakTargetsFound.Add(TargetFound);
		DebugTargetFound(TargetFound);
	}

	const FGameplayAbilityTargetingLocationInfo StartLocation = CreateTargetingSource();
	const FGameplayAbilityTargetDataHandle TargetDataHandle = StartLocation.MakeTargetDataHandleFromActors(WeakTargetsFound);
	const FGameplayEffectSpecHandle EffectSpecHandle = MakeOutgoingGameplayEffectSpec(ResolvedCastEffectClass, GetCachedCastEffectLevel());

	ApplyEffectToTargets(TargetDataHandle, EffectSpecHandle);
}

void UCombatAbility_Cast::ApplyEffectToTargets(const FGameplayAbilityTargetDataHandle TargetDataHandle, const FGameplayEffectSpecHandle EffectSpecHandle)
{
	if (TargetDataHandle.Num() > 0 && EffectSpecHandle.IsValid())
	{
		if (CommitTime == ECombatCastCommitTime::TargetsAcquired && !K2_CommitAbility())
		{
			return;
		}
		
		const int32 HitCount = TargetDataHandle.Num();
		TMap<FGameplayTag, float> Magnitudes;
		Magnitudes.Add(Tag_Combat_Data_CastHits, HitCount);
		ApplyCastMagnitudes(GetAvatarActorFromActorInfo(), EffectSpecHandle, Magnitudes);
		
		const TArray<FActiveGameplayEffectHandle> Handles = K2_ApplyGameplayEffectSpecToTarget(EffectSpecHandle, TargetDataHandle);
		DebugEffectAppliedToTargets(HitCount, Handles);
	}
}

void UCombatAbility_Cast::ApplyCastMagnitudes(const AActor* Source, const FGameplayEffectSpecHandle& TargetEffectSpecHandle, TMap<FGameplayTag, float>& Magnitudes) const
{
	if (IsValid(Source) && TargetEffectSpecHandle.IsValid())
	{
		TMap<FGameplayTag, float> NewMagnitudes;
		GetAdditionalCombatMagnitudes(Source, TargetEffectSpecHandle.Data->Def, NewMagnitudes);
		Magnitudes.Append(NewMagnitudes);
	
		if (!Magnitudes.IsEmpty())
		{
			for (const TPair<FGameplayTag, float>& Magnitude : Magnitudes)
			{
				const FGameplayTag MagnitudeTag = Magnitude.Key;
				const float MagnitudeValue = Magnitude.Value;
				TargetEffectSpecHandle.Data.Get()->SetSetByCallerMagnitude(MagnitudeTag, MagnitudeValue);
			}
		}
	}
}

void UCombatAbility_Cast::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	RemoveConfirmationEffect();
	RemoveSuccessfulCastEffect();
	PendingCastRequest = nullptr;
	
	if (CommitTime == ECombatCastCommitTime::AbilityEnds)
	{
		K2_CommitAbility();
	}
	
	ClearCachedCastConfiguration();
	FinishLatentTasks({ CastEventTask, SpawnCastTask, TargetingTask, WaitTargetConfirmationTask, WaitDelayTask });
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

#pragma region Getters
TSubclassOf<UGameplayEffect> UCombatAbility_Cast::GetCastEffectClass_Implementation() const
{
	return CastEffectClass;
}

float UCombatAbility_Cast::GetCastEffectLevel_Implementation() const
{
	return CastEffectLevel;
}

UTargetingPreset* UCombatAbility_Cast::GetTargetingPreset_Implementation() const
{
	return TargetingPreset;
}

TSubclassOf<AGameplayAbilityTargetActor> UCombatAbility_Cast::GetTargetingActorClass_Implementation() const
{
	return TargetingActorClass;
}

TSubclassOf<AActor> UCombatAbility_Cast::GetCastActorClass_Implementation() const
{
	return CastActorClass;
}

TSubclassOf<UCombatEffect_WaitingForConfirmation> UCombatAbility_Cast::GetConfirmationStateEffectClass_Implementation() const
{
	return ConfirmationStateEffectClass;
}

TSubclassOf<UGameplayEffect> UCombatAbility_Cast::GetSuccessfulCastEffectClass_Implementation() const
{
	return SuccessfulCastEffectClass;
}
#pragma endregion

#pragma region Cache
TSubclassOf<UGameplayEffect> UCombatAbility_Cast::GetCachedCastEffectClass() const
{
	return bHasCachedCastConfiguration ? CachedCastEffectClass : GetCastEffectClass();
}

float UCombatAbility_Cast::GetCachedCastEffectLevel() const
{
	return bHasCachedCastConfiguration ? CachedCastEffectLevel : GetCastEffectLevel();
}

UTargetingPreset* UCombatAbility_Cast::GetCachedTargetingPreset() const
{
	return bHasCachedCastConfiguration ? CachedTargetingPreset.Get() : GetTargetingPreset();
}

TSubclassOf<AGameplayAbilityTargetActor> UCombatAbility_Cast::GetCachedTargetingActorClass() const
{
	return bHasCachedCastConfiguration ? CachedTargetingActorClass : GetTargetingActorClass();
}

TSubclassOf<AActor> UCombatAbility_Cast::GetCachedCastActorClass() const
{
	return bHasCachedCastConfiguration ? CachedCastActorClass : GetCastActorClass();
}

TSubclassOf<UCombatEffect_WaitingForConfirmation> UCombatAbility_Cast::GetCachedConfirmationStateEffectClass() const
{
	return bHasCachedCastConfiguration ? CachedConfirmationStateEffectClass : GetConfirmationStateEffectClass();
}

TSubclassOf<UGameplayEffect> UCombatAbility_Cast::GetCachedSuccessfulCastEffectClass() const
{
	return bHasCachedCastConfiguration ? CachedSuccessfulCastEffectClass : GetSuccessfulCastEffectClass();
}

void UCombatAbility_Cast::CacheResolvedCastConfiguration()
{
	CachedCastEffectClass = GetCastEffectClass();
	CachedCastEffectLevel = GetCastEffectLevel();
	CachedTargetingPreset = GetTargetingPreset();
	CachedTargetingActorClass = GetTargetingActorClass();
	CachedCastActorClass = GetCastActorClass();
	CachedConfirmationStateEffectClass = GetConfirmationStateEffectClass();
	CachedSuccessfulCastEffectClass = GetSuccessfulCastEffectClass();
	bHasCachedCastConfiguration = true;
}

void UCombatAbility_Cast::ClearCachedCastConfiguration()
{
	CachedCastEffectClass = nullptr;
	CachedCastEffectLevel = 0.f;
	CachedTargetingPreset = nullptr;
	CachedTargetingActorClass = nullptr;
	CachedCastActorClass = nullptr;
	CachedConfirmationStateEffectClass = nullptr;
	CachedSuccessfulCastEffectClass = nullptr;
	bHasCachedCastConfiguration = false;
}
#pragma endregion

#pragma region Debug
void UCombatAbility_Cast::DebugTargetFound(const AActor* TargetFound) const
{
#if WITH_EDITOR
	if (bEnableDebug)
	{
		const FString& DebugMessage = FString::Printf(TEXT("Cast Ability found target %s."), *GetNameSafe(TargetFound));
		AddDebugMessage(DebugMessage);	
	}
#endif
}

void UCombatAbility_Cast::DebugEffectAppliedToTargets(const int32 HitCount, const TArray<FActiveGameplayEffectHandle>& Handles) const
{
#if WITH_EDITOR
	if (bEnableDebug)
	{
		int32 AppliedEffects = 0;
		if (!Handles.IsEmpty())
		{
			for (int32 Idx = 0; Idx < Handles.Num(); Idx++)
			{
				if (Handles[Idx].WasSuccessfullyApplied())
				{
					AppliedEffects++;
				}
			}
		}
			
		const FString& DebugMessage = FString::Printf(TEXT("Cast Ability received %d target(s) and applied %d effect(s)."), HitCount, AppliedEffects);
		AddDebugMessage(DebugMessage);
	}
#endif
}
#pragma endregion

#if WITH_EDITOR
EDataValidationResult UCombatAbility_Cast::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	auto Invalidate = [&](const FText& ErrorMessage)
	{
		Context.AddError(ErrorMessage);
		Result = EDataValidationResult::Invalid;
	};

	if (GetCastEffectLevel() <= 0.f)
	{
		static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "InvalidEffectLevel", "Cast Effect Level must be greater than zero."); 
		Invalidate(ErrorMessage);
	}

	switch (Targeting)
	{
		case ECombatCastTargeting::TargetingSystem:
		{
			if (!IsValid(GetTargetingPreset()))
			{
				static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "MissingTargetingPreset", "Targeting Preset must be set when Targeting is TargetingSystem."); 
				Invalidate(ErrorMessage);
			}
			break;
		}
		case ECombatCastTargeting::SpawnActor:
		{
			if (!IsValid(GetCastActorClass()))
			{
				static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "MissingCastActorClass", "Cast Actor Class must be set when Targeting is SpawnActor."); 
				Invalidate(ErrorMessage);
			}
			break;
		}
		case ECombatCastTargeting::WaitForConfirmation:
		{
			if (!IsValid(GetTargetingActorClass()))
			{
				static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "MissingTargetingActorClass", "Targeting Actor Class must be set when Targeting is WaitForConfirmation."); 
				Invalidate(ErrorMessage);
			}
			break;
		}
		case ECombatCastTargeting::WaitForConfirmationAndSpawnActor:
		{
			if (!IsValid(GetTargetingActorClass()))
			{
				static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "MissingTargetingActorClassHybrid", "Targeting Actor Class must be set when Targeting is WaitForConfirmationAndSpawnActor."); 
				Invalidate(ErrorMessage);
			}

			if (!IsValid(GetCastActorClass()))
			{
				static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "MissingCastActorClassHybrid", "Cast Actor Class must be set when Targeting is WaitForConfirmationAndSpawnActor."); 
				Invalidate(ErrorMessage);
			}
			break;
		}
	}

	if (IsValid(GetCastActorClass()) && !GetCastActorClass()->ImplementsInterface(UCombatCastInterface::StaticClass()))
	{
		static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "CastActorMissingInterface", "Cast Actor Class must implement CombatCastInterface."); 
		Invalidate(ErrorMessage);
	}

	if (CastTrigger == ECombatCastTrigger::Delayed)
	{
		if (ActivationDelay <= 0.f)
		{
			static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "InvalidActivationDelay", "Activation Delay must be greater than zero when Cast Trigger is Delayed.");
			Invalidate(ErrorMessage);
		}

		if (Targeting != ECombatCastTargeting::TargetingSystem && Targeting != ECombatCastTargeting::SpawnActor)
		{
			static const FText ErrorMessage = NSLOCTEXT("CombatAbilityCast", "DelayedUnsupportedTargeting", "Delayed Cast Trigger only supports TargetingSystem or SpawnActor.");
			Invalidate(ErrorMessage);
		}
	}

	return Result;
}
#endif