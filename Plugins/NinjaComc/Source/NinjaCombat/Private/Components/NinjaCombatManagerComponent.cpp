// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatManagerComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "NinjaCombatActorPoolFunctionLibrary.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatSettings.h"
#include "NinjaCombatTags.h"
#include "TimerManager.h"
#include "Abilities/GameplayAbilityTargetActor.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "AbilitySystem/Effects/CombatEffect_RiposteOpportunity.h"
#include "Components/ArrowComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatActorPoolComponent.h"
#include "Components/NinjaCombatComboManagerComponent.h"
#include "Components/NinjaCombatDissolveComponent.h"
#include "Components/NinjaCombatMotionWarpingComponent.h"
#include "Components/NinjaCombatPhysicalAnimationComponent.h"
#include "Components/NinjaCombatWeaponManagerComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Damage/NinjaCombatDamageCosmetics.h"
#include "Damage/NinjaCombatDamageMitigation.h"
#include "Damage/NinjaCombatDamageOutcome.h"
#include "Data/NinjaCombatDamageDataAsset.h"
#include "Data/NinjaCombatDefenseDataAsset.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/NinjaCombatMarkerActor.h"
#include "GameFramework/NinjaCombatMeleeScan.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/CombatSystemInterface.h"
#include "Interfaces/Components/CombatDefenseManagerInterface.h"
#include "Interfaces/Components/CombatWeaponManagerInterface.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UNinjaCombatManagerComponent::UNinjaCombatManagerComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);

	bWantsInitializeComponent = true;
	bBindToAbilityComponent = true;
	bIsStaggered = false;
	bIsKnockedDown = false;
	bIsRagdoll = false;
	bIsDead = false;
	bFinishDyingStarted = false;
	bRotateControllerToTarget = true;
	bLockControllerPitch = false;
	bLockControllerYaw = true;
	bInParryAttackerWindow = false;
	bInParryVictimWindow = false;
	bShouldPauseAnimations = true;
	bTargetingControlsStrafingState = true;
	bCanEnterKnockedDownState = false;
	RiposteEffectLevel = 1.f;
	RotationInterpSpeed = 360.f;
	TargetMarkerActorClass = GetDefault<UNinjaCombatSettings>()->DefaultTargetLockActorClass;
	RiposteGameplayEffectClass = UCombatEffect_RiposteOpportunity::StaticClass();
	DeathAbilityQuery = FGameplayTagQuery::MakeQuery_MatchTag(Tag_Combat_Ability_Death);

	if (DefenseData == nullptr)
	{
		static ConstructorHelpers::FObjectFinder<UNinjaCombatDefenseDataAsset> DefaultDefenseDataRef(TEXT("/Script/NinjaCombat.NinjaCombatDefenseDataAsset'/NinjaCombat/Data/Defense_Generic.Defense_Generic'"));
		if (DefaultDefenseDataRef.Succeeded())
		{
			DefenseData = DefaultDefenseDataRef.Object;
		}	
	}

	if (DamageData == nullptr)
	{
		static ConstructorHelpers::FObjectFinder<UNinjaCombatDamageDataAsset> DefaultDamageDataRef(TEXT("/Script/NinjaCombat.NinjaCombatDamageDataAsset'/NinjaCombat/Data/Damage_Generic.Damage_Generic'"));
		if (DefaultDamageDataRef.Succeeded())
		{
			DamageData = DefaultDamageDataRef.Object;
		}
	}
}

void UNinjaCombatManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();

	// Make sure that the correct Damage Manager is used by the Damage Taken List.
	// This could be this component or a different implementation of the interface.
	//
	UActorComponent* DamageManager = GetAndCacheDamageManager();
	DamageTakenList.SetDamageManager(DamageManager);
}

void UNinjaCombatManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	CachedForwardReference = ICombatSystemInterface::Execute_GetCombatForwardReference(GetOwner());
	if (CachedForwardReference == nullptr)
	{
		CachedForwardReference = CreateForwardReference();
	}
}

void UNinjaCombatManagerComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, bIsRagdoll);
	DOREPLIFETIME(ThisClass, CombatTarget);
	DOREPLIFETIME(ThisClass, DamageTakenList);

	DOREPLIFETIME_CONDITION(ThisClass, bInParryAttackerWindow, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ThisClass, bInParryVictimWindow, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ThisClass, bIsBlocking, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ThisClass, bIsInvulnerable, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ThisClass, bIsStaggered, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ThisClass, bIsKnockedDown, COND_SkipOwner);
	DOREPLIFETIME_CONDITION(ThisClass, bIsDead, COND_SkipOwner);
}

void UNinjaCombatManagerComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	RotateToTarget(DeltaTime);
}

void UNinjaCombatManagerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (auto It = MeleeScanTimerHandles.CreateIterator(); It; ++It)
	{
		FTimerHandle TimerHandle = It.Value(); 
		GetWorld()->GetTimerManager().ClearTimer(TimerHandle);
		It.RemoveCurrent();
	}
	
	Super::EndPlay(EndPlayReason);
}

USceneComponent* UNinjaCombatManagerComponent::GetForwardReference() const
{
	return CachedForwardReference;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheComboManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedComboManager = ICombatSystemInterface::Execute_GetComboManagerComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}
	
	if (!IsValid(CachedComboManager))
	{
		CachedComboManager = CreateComboManagerComponent();
		check(IsValid(CachedComboManager) && CachedComboManager->Implements<UCombatComboManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Combo Manager of type '%s' for '%s'.", *GetNameSafe(CachedComboManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedComboManager;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheDamageManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedDamageManager = ICombatSystemInterface::Execute_GetDamageManagerComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}
	
	if (!IsValid(CachedDamageManager))
	{
		CachedDamageManager = CreateDamageManagerComponent();
		check(IsValid(CachedDamageManager) && CachedDamageManager->Implements<UCombatDamageManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Damage Manager of type '%s' for '%s'.", *GetNameSafe(CachedDamageManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedDamageManager;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheDefenseManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedDefenseManager = ICombatSystemInterface::Execute_GetDefenseManagerComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}
	
	if (!IsValid(CachedDefenseManager))
	{
		CachedDefenseManager = CreateDefenseManagerComponent();
		check(IsValid(CachedDefenseManager) && CachedDefenseManager->Implements<UCombatDefenseManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Defense Manager of type '%s' for '%s'.", *GetNameSafe(CachedDefenseManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedDefenseManager;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheDissolveManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedDissolveManager = ICombatSystemInterface::Execute_GetDissolveManagerComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}
	
	if (!IsValid(CachedDissolveManager))
	{
		CachedDissolveManager = CreateDissolveManagerComponent();
		check(IsValid(CachedDissolveManager) && CachedDissolveManager->Implements<UCombatDissolveManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Dissolve Manager of type '%s' for '%s'.", *GetNameSafe(CachedDissolveManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedDissolveManager;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheMotionWarping()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedMotionWarping = ICombatSystemInterface::Execute_GetMotionWarpingComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}
	
	if (!IsValid(CachedMotionWarping))
	{
		CachedMotionWarping = CreateMotionWarpingComponent();
		check(IsValid(CachedMotionWarping) && CachedMotionWarping->Implements<UCombatMotionWarpingInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Motion Warping component of type '%s' for '%s'.", *GetNameSafe(CachedMotionWarping->GetClass()), *GetNameSafe(GetOwner()));		
	}

	return CachedMotionWarping;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheParryManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedParryManager = ICombatSystemInterface::Execute_GetParryManagerComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}	
	
	if (!IsValid(CachedParryManager))
	{
		CachedParryManager = CreateParryManagerComponent();
		check(IsValid(CachedParryManager) && CachedParryManager->Implements<UCombatParryManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Parry Manager of type '%s' for '%s'.", *GetNameSafe(CachedParryManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedParryManager;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCachePhysicalAnimation()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedPhysicalAnimation = ICombatSystemInterface::Execute_GetPhysicalAnimationComponent(GetOwner());	
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}	
	
	if (!IsValid(CachedPhysicalAnimation))
	{
		CachedPhysicalAnimation = CreatePhysicalAnimationComponent();
		check(IsValid(CachedPhysicalAnimation) && CachedPhysicalAnimation->Implements<UCombatPhysicalAnimationInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Physical Animation component of type '%s' for '%s'.", *GetNameSafe(CachedPhysicalAnimation->GetClass()), *GetNameSafe(GetOwner()));		
	}

	return CachedPhysicalAnimation;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheTargetManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedTargetManager = ICombatSystemInterface::Execute_GetTargetManagerComponent(GetOwner());
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}	
	
	if (!IsValid(CachedTargetManager))
	{
		CachedTargetManager = CreateTargetManagerComponent();
		check(IsValid(CachedTargetManager) && CachedTargetManager->Implements<UCombatDefenseManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Target Manager of type '%s' for '%s'.", *GetNameSafe(CachedTargetManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedTargetManager;
}

UActorComponent* UNinjaCombatManagerComponent::GetAndCacheWeaponManager()
{
	if (GetOwner()->Implements<UCombatSystemInterface>())
	{
		CachedWeaponManager = ICombatSystemInterface::Execute_GetWeaponManagerComponent(GetOwner());
	}
	else
	{
		COMBAT_LOG_ARGS(Warning, "Combat Owner %s does not implement the Combat System Interface!", *GetNameSafe(GetOwner()));
	}	
	
	if (!IsValid(CachedWeaponManager))
	{
		CachedWeaponManager = CreateWeaponManagerComponent();
		check(IsValid(CachedWeaponManager) && CachedWeaponManager->Implements<UCombatWeaponManagerInterface>());
		COMBAT_LOG_ARGS(Verbose, "Created a new Weapon Manager component of type '%s' for '%s'.", *GetNameSafe(CachedWeaponManager->GetClass()), *GetNameSafe(GetOwner()));
	}

	return CachedWeaponManager;
}

int32 UNinjaCombatManagerComponent::RegisterMeleeScanRequest(const UNinjaCombatMeleeScan* MeleeScan)
{
	int32 RequestId = INDEX_NONE;
	
	if (!IsValid(MeleeScan) && MeleeScan->HasValidScanData())
	{
		return RequestId;
	}
	
	UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponentFromOwner();
	if (!ensure(IsValid(AbilityComponent)))
	{
		return RequestId;
	}

	if (OwnerHasAuthority())
	{
		FGameplayEventData Payload;
		Payload.EventTag = Tag_Combat_Event_MeleeScan_Start;
		Payload.Instigator = MeleeScan->GetInstigator();
		Payload.Target = GetOwner();
		Payload.OptionalObject = MeleeScan;
		AbilityComponent->HandleGameplayEvent(Tag_Combat_Event_MeleeScan_Start, &Payload);
		RequestId = FMath::Rand();
	}
	
	const FGameplayTag TrailGameplayCueTag = MeleeScan->GetTrailGameplayCueTag();
	if (TrailGameplayCueTag.IsValid() && !UKismetSystemLibrary::IsDedicatedServer(GetWorld()))
	{
		FGameplayCueParameters Parameters;
		Parameters.EffectCauser = MeleeScan->GetCauser();
		Parameters.SourceObject = MeleeScan;
		UNinjaCombatFunctionLibrary::AddGameplayCueLocally(GetOwner(), TrailGameplayCueTag, Parameters);
		RequestId = FMath::Rand();
	}

	if (RequestId != INDEX_NONE)
	{
		MeleeScanMap.Add(RequestId, MeleeScan);

		const float Duration = MeleeScan->GetDuration();
		if (!FMath::IsNearlyZero(Duration))
		{
			FTimerHandle TimerHandle;
			const FTimerDelegate TimerDelegate = FTimerDelegate::CreateUObject(this, &ThisClass::CancelMeleeScanRequest, RequestId);
			GetWorld()->GetTimerManager().SetTimer(TimerHandle, TimerDelegate, Duration, false);

			if (TimerHandle.IsValid())
			{
				MeleeScanTimerHandles.Add(RequestId, TimerHandle);
			}
		}
	}

	if (!MeleeScanMap.IsEmpty() && !AbilityComponent->HasMatchingGameplayTag(Tag_Combat_State_ActiveMeleeScan))
	{
		AbilityComponent->AddLooseGameplayTag(Tag_Combat_State_ActiveMeleeScan);
	}

	if (MeleeScan->IsParry() && !AbilityComponent->HasMatchingGameplayTag(Tag_Combat_State_Parry_Attacker))
	{
		AbilityComponent->AddLooseGameplayTag(Tag_Combat_State_Parry_Attacker);
	}
	
	if (MeleeScan->CanBeParried() && !AbilityComponent->HasMatchingGameplayTag(Tag_Combat_State_Parry_Victim))
	{
		AbilityComponent->AddLooseGameplayTag(Tag_Combat_State_Parry_Victim);
	}
	
	return RequestId;
}

void UNinjaCombatManagerComponent::CancelMeleeScanRequest(const int32 RequestId)
{
	if (RequestId == INDEX_NONE || !MeleeScanMap.Contains(RequestId))
	{
		return;
	}

	UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponentFromOwner();
	if (!ensure(IsValid(AbilityComponent)))
	{
		return;
	}

	const UNinjaCombatMeleeScan* MeleeScan = MeleeScanMap.FindAndRemoveChecked(RequestId);

	if (OwnerHasAuthority())
	{
		FGameplayEventData Payload;
		Payload.EventTag = Tag_Combat_Event_MeleeScan_Stop;
		Payload.Instigator = MeleeScan->GetInstigator();
		Payload.Target = GetOwner();
		Payload.OptionalObject = MeleeScan;
		AbilityComponent->HandleGameplayEvent(Tag_Combat_Event_MeleeScan_Stop, &Payload);
	}

	if (MeleeScan->IsParry())
	{
		AbilityComponent->RemoveLooseGameplayTag(Tag_Combat_State_Parry_Attacker);
	}
	
	if (MeleeScan->CanBeParried())
	{
		AbilityComponent->RemoveLooseGameplayTag(Tag_Combat_State_Parry_Victim);
	}
	
	const FGameplayTag TrailGameplayCueTag = MeleeScan->GetTrailGameplayCueTag();
	if (TrailGameplayCueTag.IsValid() && !UKismetSystemLibrary::IsDedicatedServer(GetWorld()))
	{
		FGameplayCueParameters Parameters;
		Parameters.EffectCauser = MeleeScan->GetCauser();
		Parameters.SourceObject = MeleeScan;
		UNinjaCombatFunctionLibrary::RemoveGameplayCueLocally(GetOwner(), TrailGameplayCueTag, Parameters);
	}

	if (MeleeScanTimerHandles.Contains(RequestId))
	{
		FTimerHandle TimerHandle = MeleeScanTimerHandles.FindAndRemoveChecked(RequestId); 
		GetWorld()->GetTimerManager().ClearTimer(TimerHandle);
	}

	if (MeleeScanMap.IsEmpty())
	{
		AbilityComponent->RemoveLooseGameplayTag(Tag_Combat_State_ActiveMeleeScan);	
	}
}

void UNinjaCombatManagerComponent::BroadcastAttack(const FGameplayTagContainer AbilityTags)
{
	AActor* CurrentTarget = Execute_GetCombatTarget(this);
	OnAttackStarted.Broadcast(this, AbilityTags, CurrentTarget);
}

void UNinjaCombatManagerComponent::ReceiveDamageAppliedToTarget(UActorComponent* TargetDamageComponent, const FDamageEntry& DamageEntry)
{
	HandleDamageAppliedToTarget(TargetDamageComponent, DamageEntry);
}

void UNinjaCombatManagerComponent::HandleDamageAppliedToTarget_Implementation(UActorComponent* TargetDamageComponent, const FDamageEntry& DamageEntry)
{
	if (!IsValid(TargetDamageComponent) || !DamageEntry.IsValid())
	{
		return;
	}

	if (OwnerHasAuthority())
	{
		TryApplyRiposteEffect(TargetDamageComponent, DamageEntry);
	}
}

void UNinjaCombatManagerComponent::TryApplyRiposteEffect(UActorComponent* TargetDamageComponent, const FDamageEntry& DamageEntry)
{
	if (DamageEntry.CapturedSourceTags.HasTagExact(Tag_Combat_Ability_Parry) && DamageEntry.IsStaggeringHit() && IsValid(RiposteGameplayEffectClass))
	{
		AActor* Target = TargetDamageComponent->GetOwner();
		const UAbilitySystemComponent* TargetAbilityComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(Target);
		const FGameplayEffectContextHandle EffectContextHandle = TargetAbilityComponent->MakeEffectContext();
		const FGameplayEffectSpecHandle SpecHandle = TargetAbilityComponent->MakeOutgoingSpec(RiposteGameplayEffectClass, RiposteEffectLevel, EffectContextHandle);
		if (SpecHandle.IsValid())
		{
			UAbilitySystemComponent* MyAbilityComponent = GetAbilitySystemComponentFromOwner();
			const FActiveGameplayEffectHandle ActiveHandle = MyAbilityComponent->ApplyGameplayEffectSpecToSelf(*SpecHandle.Data.Get());

			if (ActiveHandle.IsValid() && ActiveHandle.WasSuccessfullyApplied())
			{
				RiposteHandles.Add(Target, ActiveHandle);

				FOwnerDiedDelegate RiposteTargetDied;
				RiposteTargetDied.BindDynamic(this, &ThisClass::HandleRiposteTargetDied);
				Execute_BindToOwnerDiedDelegate(TargetDamageComponent, RiposteTargetDied);
			}
		}
	}	
}

void UNinjaCombatManagerComponent::OnAbilitySystemComponentReceived()
{
    UAbilitySystemComponent* AbilitySystemComponent = GetCachedAbilitySystemComponent();
    if (!IsValid(AbilitySystemComponent))
    {
        return;
    }

    struct FLocalRegisterEntry
    {
        FGameplayTag Tag;
        FDelegateHandle* OutHandlePtr = nullptr;
        bool ThisClass::* OptionalFlag = nullptr;
        void (ThisClass::* RepNotify)(bool) = nullptr;
    };
	
	const bool bShouldSyncInitialValue = OwnerHasAuthority() || OwnerIsLocallyControlled();

    // Registers a gameplay tag listener and synchronizes the initial state.
    auto Register = [&](const FLocalRegisterEntry& Entry)
    {
        if (ensureAlways(Entry.OutHandlePtr))
        {
            *Entry.OutHandlePtr = AbilitySystemComponent->RegisterGameplayTagEvent(Entry.Tag, EGameplayTagEventType::NewOrRemoved)
                .AddUObject(this, &ThisClass::HandleTagChanged);
        }

        if (Entry.OptionalFlag)
        {
        	bool& FlagRef = this->*(Entry.OptionalFlag);
        	
        	if (bShouldSyncInitialValue)
        	{
        		const bool bInitialValue = AbilitySystemComponent->HasMatchingGameplayTag(Entry.Tag);
        		const bool bPreviousValue = FlagRef;
        		FlagRef = bInitialValue;

        		if (Entry.RepNotify)
        		{
        			(this->*Entry.RepNotify)(bPreviousValue);
        		}	
        	}
        	else
        	{
        		// Always initialize even when not syncing, for clean state.
        		FlagRef = false;
        	}
        }
    };

    const FLocalRegisterEntry Entries[] = {
        { Tag_Combat_State_Blocking,       &BlockingTagHandle,       &ThisClass::bIsBlocking,       &ThisClass::OnRep_IsBlocking },
        { Tag_Combat_State_Invulnerable,   &InvulnerabilityTagHandle,&ThisClass::bIsInvulnerable,   &ThisClass::OnRep_IsInvulnerable },
        { Tag_Combat_State_Staggered,      &StaggeredTagHandle,      &ThisClass::bIsStaggered,      &ThisClass::OnRep_IsStaggered },
        { Tag_Combat_State_Strafing,       &StrafingTagHandle,       &ThisClass::bIsStrafing,       &ThisClass::OnRep_IsStrafing },
        { Tag_Combat_State_KnockedDown,    &KnockedDownTagHandle,    &ThisClass::bIsKnockedDown,    &ThisClass::OnRep_IsKnockedDown },
        { Tag_Combat_Opportunity_Riposte,  &RiposteTagHandle },
        { Tag_Combat_State_Dead,           &DeathTagHandle },
    };

    for (const FLocalRegisterEntry& Entry : Entries)
    {
        Register(Entry);
    }
}

void UNinjaCombatManagerComponent::HandleTagChanged(const FGameplayTag CallbackTag, const int32 NewCount)
{
	const bool bCanChangeStates = OwnerHasAuthority() || OwnerIsLocallyControlled(); 
	if (!bCanChangeStates)
	{
		return;
	}
	
	const bool bHasTagCount = NewCount > 0;
	
	// Small internal helper for replicated toggles and calling their rep notifies.
	auto UpdateFlagAndNotify = [&](bool& Flag, void (ThisClass::*RepNotify)(bool))
	{
		const bool PreviousValue = Flag;
		if (PreviousValue != bHasTagCount)
		{
			Flag = bHasTagCount;
			(this->*RepNotify)(PreviousValue);
		}
	};
	
	// Simple cases: we'll use the lambda helper.
	if (CallbackTag == Tag_Combat_State_Blocking)
	{
		UpdateFlagAndNotify(bIsBlocking, &ThisClass::OnRep_IsBlocking);
	}
	else if (CallbackTag == Tag_Combat_State_Invulnerable)
	{
		UpdateFlagAndNotify(bIsInvulnerable, &ThisClass::OnRep_IsInvulnerable);
	}
	else if (CallbackTag == Tag_Combat_State_Staggered)
	{
		UpdateFlagAndNotify(bIsStaggered, &ThisClass::OnRep_IsStaggered);
	}
	else if (CallbackTag == Tag_Combat_State_KnockedDown)
	{
		UpdateFlagAndNotify(bIsKnockedDown, &ThisClass::OnRep_IsKnockedDown);
	}
	
	// Special cases: we'll keep them explicit.
	else if (CallbackTag == Tag_Combat_State_Strafing)
	{
		SetStrafing(bHasTagCount);
	}
	else if (CallbackTag == Tag_Combat_State_Parry_Attacker)
	{
		const bool bPreviousValue = bInParryAttackerWindow;
		bInParryAttackerWindow = bHasTagCount;
		OnRep_InParryAttackerWindow(bPreviousValue);
	}
	else if (CallbackTag == Tag_Combat_State_Parry_Victim)
	{
		const bool bPreviousValue = bInParryVictimWindow;
		const bool bCurrentValue = bHasTagCount;

		if (bPreviousValue != bCurrentValue)
		{
			bInParryVictimWindow = bCurrentValue;
			OnRep_InParryVictimWindow(bPreviousValue);
		}
	}
	else if (CallbackTag == Tag_Combat_Opportunity_Riposte)
	{
		const bool bPreviousValue = bInRiposteWindow;
		bInRiposteWindow = bHasTagCount;
		OnRep_InRiposteWindow(bPreviousValue);
	}
	else if (CallbackTag == Tag_Combat_State_Dead)
	{
		bIsDead = bHasTagCount;
		OnRep_IsDead();
	}	
}

void UNinjaCombatManagerComponent::OnAbilitySystemComponentReset()
{
	UAbilitySystemComponent* AbilitySystemComponent = GetCachedAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}

	struct FLocalUnregisterEntry
	{
		FDelegateHandle* Handle = nullptr;
		FGameplayTag Tag;
		bool ThisClass::* OptionalFlag = nullptr;
	};
	
	// Unregisters a tag handle and resets the control flag.
	auto Unregister = [&](const FLocalUnregisterEntry& Entry)
	{
		if (Entry.Handle && Entry.Handle->IsValid())
		{
			AbilitySystemComponent->UnregisterGameplayTagEvent(*Entry.Handle, Entry.Tag, EGameplayTagEventType::NewOrRemoved);
			Entry.Handle->Reset();
		}
		
		if (Entry.OptionalFlag)
		{
			bool& FlagRef = this->*(Entry.OptionalFlag);
			FlagRef = false;				
		}		
	};
	
	const FLocalUnregisterEntry Entries[] = {
		{ &BlockingTagHandle,		Tag_Combat_State_Blocking,		&ThisClass::bIsBlocking },
		{ &InvulnerabilityTagHandle,	Tag_Combat_State_Invulnerable,	&ThisClass::bIsInvulnerable },
		{ &StaggeredTagHandle,		Tag_Combat_State_Staggered,		&ThisClass::bIsStaggered },
		{ &StrafingTagHandle,		Tag_Combat_State_Strafing,		&ThisClass::bIsStrafing },
		{ &KnockedDownTagHandle,		Tag_Combat_State_KnockedDown,	&ThisClass::bIsKnockedDown },
		{ &RiposteTagHandle,			Tag_Combat_Opportunity_Riposte },
		{ &DeathTagHandle,			Tag_Combat_State_Dead },
	};
	
	for (const FLocalUnregisterEntry& Entry : Entries)
	{
		Unregister(Entry);
	}	
}

AActor* UNinjaCombatManagerComponent::GetCombatTarget_Implementation() const
{
	return CombatTarget;
}

void UNinjaCombatManagerComponent::SetCombatTarget_Implementation(AActor* NewCombatTarget)
{
	const bool bCanPredictLocally = bCanPredictTarget && OwnerIsLocallyControlled();
	
	if (OwnerHasAuthority() || bCanPredictLocally)
	{
		AActor* OldCombatTarget = CombatTarget;
		if (IsValid(OldCombatTarget))
		{
			OldCombatTarget->OnDestroyed.RemoveAll(this);
			
			UNinjaCombatManagerComponent* OtherCombatManager = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(NewCombatTarget);
			if (IsValid(OtherCombatManager))
			{
				UActorComponent* OtherDamageManager = OtherCombatManager->GetAndCacheDamageManager();
				if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(OtherDamageManager))
				{
					Execute_UnbindFromOwnerDiedDelegate(OtherDamageManager, this);
				}
			}
		}
		
		CombatTarget = NewCombatTarget;
		if (IsValid(CombatTarget))
		{
			CombatTarget->OnDestroyed.AddDynamic(this, &ThisClass::HandleCombatTargetDestroyed);

			UNinjaCombatManagerComponent* OtherCombatManager = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(NewCombatTarget);
			if (IsValid(OtherCombatManager))
			{
				UActorComponent* OtherDamageManager = OtherCombatManager->GetAndCacheDamageManager();
				if (UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(OtherDamageManager))
				{
					FOwnerDiedDelegate OwnerDiedDelegate;
					OwnerDiedDelegate.BindDynamic(this, &ThisClass::HandleCombatTargetDeath);
					Execute_BindToOwnerDiedDelegate(OtherDamageManager, OwnerDiedDelegate);
				}
			}
		}
		
		OnRep_CombatTarget(OldCombatTarget);
		if (bTargetingControlsStrafingState)
		{
			const bool bShouldStrafe = IsValid(CombatTarget);
			SetStrafing(bShouldStrafe);
		}
	}
	
	if (!OwnerHasAuthority() && OwnerIsLocallyControlled())
	{
		// Local players without network authority must replicate the value from server.
		// This needs to happen regardless of local prediction of the value.
		//
		Server_SetCombatTarget(NewCombatTarget);
	}
}

AGameplayAbilityTargetActor* UNinjaCombatManagerComponent::GetAbilityTargetActor_Implementation() const
{
	if (AbilityTargetActor.IsValid() && AbilityTargetActor->IsValidLowLevelFast())
	{
		return AbilityTargetActor.Get();
	}

	return nullptr;
}

void UNinjaCombatManagerComponent::SetAbilityTargetActor_Implementation(AGameplayAbilityTargetActor* NewAbilityTargetActor)
{
	AbilityTargetActor = NewAbilityTargetActor;
}

void UNinjaCombatManagerComponent::AttachTargetLockActor()
{
	if (!OwnerIsLocalPlayer())
	{
		return;
	}
	
	if (TargetLockActor == nullptr)
	{
		TargetLockActor = CreateTargetLockActor();
	}

	if (IsValid(TargetLockActor))
	{
		TargetLockActor->LockOnTarget(CombatTarget);
	}
}

void UNinjaCombatManagerComponent::HandleCombatTargetDestroyed(AActor* DestroyedActor)
{
	if (Execute_GetCombatTarget(this) == DestroyedActor)
	{
		HandleCombatTargetDeath(DestroyedActor);	
	}
}

void UNinjaCombatManagerComponent::HandleCombatTargetDeath(AActor* Actor)
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromOwner();
	if (IsValid(AbilitySystemComponent))
	{
		AbilitySystemComponent->HandleGameplayEvent(Tag_Combat_Event_Target_Dismissed, new FGameplayEventData());
	}
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
void UNinjaCombatManagerComponent::HandleRiposteTargetDied(AActor* RiposteTarget)
{
	if (IsValid(RiposteTarget) && RiposteHandles.Contains(RiposteTarget))
	{
		FActiveGameplayEffectHandle& Handle = *RiposteHandles.Find(RiposteTarget);
		
		UAbilitySystemComponent* MyAbilityComponent = GetAbilitySystemComponentFromOwner();
		MyAbilityComponent->RemoveActiveGameplayEffect(Handle);

		Handle.Invalidate();
		RiposteHandles.Remove(RiposteTarget);
	}
}

void UNinjaCombatManagerComponent::DetachTargetLockActor()
{
	if (OwnerIsLocalPlayer() && IsValid(TargetLockActor))
	{
		TargetLockActor->DismissTarget();
	}	
}

ANinjaCombatMarkerActor* UNinjaCombatManagerComponent::CreateTargetLockActor() const
{
	ANinjaCombatMarkerActor* MarkerActor = nullptr;
	
	if (!IsValid(TargetMarkerActorClass))
	{
		COMBAT_LOG(Error, "No Target Marker Actor class set!")
		return MarkerActor;
	}
	
	UNinjaCombatActorPoolComponent* Pool = UNinjaCombatActorPoolFunctionLibrary::GetCombatActorPool(GetOwner());
	if (IsValid(Pool))
	{
		MarkerActor = Pool->GetTypedActorFromPool(TargetMarkerActorClass);
	}
	
	if (!IsValid(MarkerActor))
	{
		FActorSpawnParameters SpawnParameters;
		SpawnParameters.Owner = GetOwner();
		SpawnParameters.Instigator = Cast<APawn>(GetOwner());
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
		MarkerActor = GetWorld()->SpawnActor<ANinjaCombatMarkerActor>(TargetMarkerActorClass, SpawnParameters);
	}

	return MarkerActor;	
}

void UNinjaCombatManagerComponent::ReceiveTargetingSource_Implementation(AActor* TargetingSource)
{
	// Nothing by default, but you can use this hook to notify the owner that it's
	// being targeted by a given Actor. For AI, this might be useful to define strategies.
}

void UNinjaCombatManagerComponent::ClearTargetingSource_Implementation(AActor* TargetingSource)
{
	// Nothing by default, but you can use this hook to notify the owner that it's
	// not targeted by a given Actor. For AI, this might be useful to define strategies.
}

ANinjaCombatMarkerActor* UNinjaCombatManagerComponent::GetTargetLockActor_Implementation() const
{
	return TargetLockActor;
}

void UNinjaCombatManagerComponent::MitigateDamage_Implementation(const FDamageCalculationInput& Input, FDamageCalculationOutput& Output)
{
	const AActor* TargetActor = Input.GetTargetActor();
	check(IsValid(TargetActor));

	if (IsValid(DefenseData))
	{
		for (const TObjectPtr<UNinjaCombatDamageMitigation>& Mitigation : DefenseData->MitigationPipeline)
		{
			if (!IsValid(Mitigation))
			{
				continue;
			}

			const bool bApplied = Mitigation->MitigateDamage(this, Input, Output);
			if (bApplied && Mitigation->MitigationTag.IsValid())
			{
				Output.Mitigations.AddTag(Mitigation->MitigationTag);
			}

			if (Output.bIsCancelled)
			{
				return;
			}
		}
	}

	const float Damage = Output.GetAppliedDamage();
	if (Damage > 0.f)
	{
		const float PreviousHealth = Input.GetAttributeValue(UNinjaCombatAttributeSet::GetHealthAttribute());
		const float RemainingHealth = PreviousHealth - Damage;
		Output.bIsFatal = PreviousHealth > 0.f && RemainingHealth <= 0.f;
		
		// Create a final resolution entry for health consumption, so it's handled by the modifier GE.
		FDamageMitigationEntry Entry;
		Entry.MitigationTag = Tag_Combat_Damage_Mitigation_Resolution;
		Entry.ResourceCosts.Add(UNinjaCombatAttributeSet::GetHealthAttribute(), Damage);
		Output.AddMitigation(Entry);
	}
}

void UNinjaCombatManagerComponent::CalculateDamage_Implementation(const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const
{
	UActorComponent* DefenseComponent = UNinjaCombatFunctionLibrary::GetDefenseManagerComponent(GetOwner());
	if (IsValid(DefenseComponent) && ensure(DefenseComponent->Implements<UCombatDefenseManagerInterface>()))
	{
		Execute_MitigateDamage(DefenseComponent, Input, Output);
	}
}

void UNinjaCombatManagerComponent::RegisterDamageReceived_Implementation(const FGameplayEffectSpec& EffectSpec)
{
	if (OwnerHasAuthority())
	{
		COMBAT_LOG_ARGS(Verbose, "Registering received damage for '%s'.", *GetNameSafe(GetOwner()));
		DamageTakenList.RegisterDamageTaken(EffectSpec);
	}
}

void UNinjaCombatManagerComponent::HandleDamageReceived_Implementation(const FDamageEntry& DamageEntry)
{
	const FDamageOutcomeContext OutcomeContext = ExecuteDamageOutcomes(DamageEntry);

	NotifyDamageInstigator(DamageEntry);
	BroadcastDamageGameplayEvent(OutcomeContext);
	PlayDamageGameplayCue(OutcomeContext);

	AActor* EffectCauser = DamageEntry.GetDamageCauser();
	DynamicOnDamageReceived.Broadcast(EffectCauser, GetOwner(), DamageEntry);
}

void UNinjaCombatManagerComponent::NotifyDamageInstigator(const FDamageEntry& DamageEntry)
{
	const AActor* DamageInstigator = DamageEntry.GetDamageInstigator();
	UNinjaCombatManagerComponent* CombatManager = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(DamageInstigator);

	if (IsValid(CombatManager))
	{
		UActorComponent* TargetDamageManager = GetAndCacheDamageManager();
		CombatManager->ReceiveDamageAppliedToTarget(TargetDamageManager, DamageEntry);
	}
}

void UNinjaCombatManagerComponent::BroadcastDamageGameplayEvent(const FDamageOutcomeContext& OutcomeContext)
{
	UAbilitySystemComponent* AbilitySystemComponent = GetCachedAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent) || (!OwnerHasAuthority() && !OwnerIsLocallyControlled()))
	{
		return;
	}

	const FDamageEntry& DamageEntry = OutcomeContext.DamageEntry;
	const float Magnitude = CalculateHitReactionMagnitude(DamageEntry);
	const FGameplayTag DamageEventTag = OutcomeContext.ResolvedDamageEventTag;

	FGameplayEventData* Payload = new FGameplayEventData();
	Payload->EventTag = DamageEventTag;
	Payload->Instigator = DamageEntry.EffectContext.GetInstigator();
	Payload->Target = GetOwner();
	Payload->EventMagnitude = Magnitude;
	Payload->ContextHandle = DamageEntry.EffectContext;
	Payload->InstigatorTags = DamageEntry.CapturedSourceTags;
	Payload->TargetTags = DamageEntry.CapturedTargetTags;

	if (DamageEntry.IsStaggeringHit())
	{
		AbilitySystemComponent->HandleGameplayEvent(Tag_Combat_Event_Damage_Stagger, Payload);
		COMBAT_LOG_ARGS(Verbose, "%s: Broadcasting a staggering hit.", *GetNameSafe(GetOwner()));
	}

	if (DamageEntry.IsBlockedHit())
	{
		AbilitySystemComponent->HandleGameplayEvent(Tag_Combat_Event_Damage_Blocked, Payload);
		COMBAT_LOG_ARGS(Verbose, "%s: Broadcasting a blocked hit.", *GetNameSafe(GetOwner()));
	}

	if (DamageEntry.IsBreakerHit())
	{
		AbilitySystemComponent->HandleGameplayEvent(Tag_Combat_Event_Damage_Breaker, Payload);
		COMBAT_LOG_ARGS(Verbose, "%s: Broadcasting a breaker hit.", *GetNameSafe(GetOwner()));
	}

	AbilitySystemComponent->HandleGameplayEvent(DamageEventTag, Payload);
	COMBAT_LOG_ARGS(Verbose, "%s: Broadcasting incoming damage: %s.", *GetNameSafe(GetOwner()), *DamageEventTag.ToString());
}

float UNinjaCombatManagerComponent::CalculateHitReactionMagnitude(const FDamageEntry& DamageEntry) const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetCachedAbilitySystemComponent();
	if (IsValid(AbilitySystemComponent))
	{
		const ICombatEffectContextProxyInterface* Proxy = GetDefault<UNinjaCombatSettings>()->GetDefaultEffectContextProxy();
		check(Proxy != nullptr);

		const FGameplayEffectContext* EffectContext = DamageEntry.EffectContext.Get();

		const float PreviousHealth = Proxy->GetPreviousHealthOnTarget(EffectContext);
		const float CurrentHealth = AbilitySystemComponent->GetNumericAttribute(UNinjaCombatAttributeSet::GetHealthAttribute());
		const float MaximumHealth = AbilitySystemComponent->GetNumericAttribute(UNinjaCombatAttributeSet::GetMaxHealthTotalAttribute());

		const float ActualDamageScale = PreviousHealth - CurrentHealth;
		const float NormalizedDamage = FMath::Clamp(ActualDamageScale / MaximumHealth, 0.0f, 1.0f);

		return NormalizedDamage;
	}

	return 0.f;
}

bool UNinjaCombatManagerComponent::IsStrafing() const
{
	return bIsStrafing;
}

void UNinjaCombatManagerComponent::SetStrafing(const bool bNewStrafing)
{
	if (OwnerHasAuthority())
	{
		const bool bWasStrafing = bIsStrafing; 
		bIsStrafing = bNewStrafing;
		OnRep_IsStrafing(bWasStrafing);
	}
}

bool UNinjaCombatManagerComponent::ShouldRotateToTarget() const
{
	return bRotateControllerToTarget && IsValid(CombatTarget);
}

void UNinjaCombatManagerComponent::RotateToTarget(const float DeltaTime)
{
	const APawn* CurrentPawn = Cast<APawn>(GetOwner());
	if (!IsValid(CurrentPawn))
	{
		return;
	}

	const AActor* CurrentTarget = Execute_GetCombatTarget(this);
	if (!IsValid(CurrentTarget))
	{
		return;
	}

	RotateControllerToTarget(CurrentPawn->GetController(), CurrentTarget, DeltaTime);
}

void UNinjaCombatManagerComponent::RotateControllerToTarget_Implementation(AController* Controller,
	const AActor* CurrentTarget, const float DeltaTime)
{
	if (!IsValid(Controller) || !IsValid(CurrentTarget))
	{
		return;
	}

	const FVector SourceLocation = GetOwner()->GetActorLocation();
	const FVector TargetLocation = CombatTarget->GetActorLocation();
	
	const FRotator ControllerRotation = Controller->GetControlRotation();
	FRotator DesiredRotation = UKismetMathLibrary::FindLookAtRotation(SourceLocation, TargetLocation);

	if (!bLockControllerPitch)
	{
		// Keep the original Rotation Pitch from the Controller.
		DesiredRotation.Pitch = ControllerRotation.Pitch;
	}

	if (!bLockControllerYaw)
	{
		// Keep the original Rotation Yaw from the Controller.
		DesiredRotation.Yaw = ControllerRotation.Yaw;
	}
	
	const FRotator NewRotation = UKismetMathLibrary::RInterpTo_Constant(ControllerRotation, DesiredRotation, DeltaTime, RotationInterpSpeed); 
	Controller->SetControlRotation(NewRotation);
}

void UNinjaCombatManagerComponent::PlayDamageGameplayCue(const FDamageOutcomeContext& OutcomeContext)
{
	if (UKismetSystemLibrary::IsDedicatedServer(GetWorld()))
	{
		return;
	}

	const FGameplayCueParameters CueParameters = OutcomeContext.DamageEntry.GetGameplayCueParameters();
	for (const FGameplayTag& CueTag : OutcomeContext.GameplayCueTags)
	{
		if (CueTag.IsValid())
		{
			UNinjaCombatFunctionLibrary::ExecuteGameplayCueLocally(GetOwner(), CueTag, CueParameters);
		}
	}
}

USceneComponent* UNinjaCombatManagerComponent::CreateForwardReference_Implementation() const
{
	check(IsValid(GetOwner()));
	USceneComponent* ParentComponent = GetOwner()->GetRootComponent();
	
	UArrowComponent* NewForwardReference = NewObject<UArrowComponent>(GetOwner());
	NewForwardReference->ComponentTags.Add(Tag_Combat_Component_ForwardReference.GetTag().GetTagName());
	NewForwardReference->SetVisibleFlag(false);
	NewForwardReference->SetUsingAbsoluteRotation(true);
	NewForwardReference->SetWorldRotation(FRotator::ZeroRotator);
	NewForwardReference->SetArrowColor(FLinearColor::Green);
	NewForwardReference->SetAutoActivate(true);
	NewForwardReference->RegisterComponent();
	NewForwardReference->AttachToComponent(ParentComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	GetOwner()->AddInstanceComponent(NewForwardReference);

	return NewForwardReference;
}

UActorComponent* UNinjaCombatManagerComponent::CreateComboManagerComponent_Implementation() const
{
	return CreateComponent(UNinjaCombatComboManagerComponent::StaticClass());
}

UActorComponent* UNinjaCombatManagerComponent::CreateDamageManagerComponent_Implementation() const
{
	// This is the default Damage Manager, when no extension is provided.
	return const_cast<UNinjaCombatManagerComponent*>(this);
}

UActorComponent* UNinjaCombatManagerComponent::CreateDefenseManagerComponent_Implementation() const
{
	// This is the default Defense Manager, when no extension is provided.
	return const_cast<UNinjaCombatManagerComponent*>(this);	
}

UActorComponent* UNinjaCombatManagerComponent::CreateDissolveManagerComponent_Implementation() const
{
	return CreateComponent(UNinjaCombatDissolveComponent::StaticClass());
}

UActorComponent* UNinjaCombatManagerComponent::CreateMotionWarpingComponent_Implementation() const
{
	return CreateComponent(UNinjaCombatMotionWarpingComponent::StaticClass());
}

UActorComponent* UNinjaCombatManagerComponent::CreateParryManagerComponent_Implementation() const
{
	// This is the default Parry Manager, when no extension is provided.
	return const_cast<UNinjaCombatManagerComponent*>(this);	
}

UActorComponent* UNinjaCombatManagerComponent::CreatePhysicalAnimationComponent_Implementation() const
{
	return CreateComponent(UNinjaCombatPhysicalAnimationComponent::StaticClass());
}

UActorComponent* UNinjaCombatManagerComponent::CreateWeaponManagerComponent_Implementation() const
{
	return CreateComponent(UNinjaCombatWeaponManagerComponent::StaticClass());
}

UActorComponent* UNinjaCombatManagerComponent::CreateTargetManagerComponent_Implementation() const
{
	// This is the default Target Manager, when no extension is provided.
	return const_cast<UNinjaCombatManagerComponent*>(this);		
}

UActorComponent* UNinjaCombatManagerComponent::CreateComponent(const TSubclassOf<UActorComponent>& ComponentClass) const
{
	UActorComponent* NewComponent = NewObject<UActorComponent>(GetOwner(), ComponentClass);
	NewComponent->SetAutoActivate(true);
	NewComponent->RegisterComponent();	
	GetOwner()->AddInstanceComponent(NewComponent);
	return NewComponent;	
}

void UNinjaCombatManagerComponent::GameplayCue_Combat_MeleeTrails_Implementation(const EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	if (UKismetSystemLibrary::IsDedicatedServer(GetWorld()))
    {
    	return;
    }
    	
	AActor* EffectCauser = Parameters.GetEffectCauser();
	if (!IsValid(EffectCauser) || !EffectCauser->Implements<UCombatMeleeInterface>())
	{
		return;
	}

	const FGameplayTagContainer& SourceTags = Parameters.AggregatedSourceTags;
	const FGameplayTagContainer& TargetTags = Parameters.AggregatedTargetTags;
	
	if (EventType == EGameplayCueEvent::OnActive)
	{
		ICombatMeleeInterface::Execute_StartMeleeTrailsCosmetics(EffectCauser, SourceTags, TargetTags);
	}
	else if (EventType == EGameplayCueEvent::Removed)
	{
		ICombatMeleeInterface::Execute_StopMeleeTrailsCosmetics(EffectCauser, SourceTags, TargetTags);
	}
}

void UNinjaCombatManagerComponent::GameplayCue_Combat_Hit_Implementation(const EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	if (EventType == EGameplayCueEvent::Executed)
	{
		ExecuteDamageCosmetics(Parameters);
	}
}

void UNinjaCombatManagerComponent::GameplayCue_Combat_KnockedOut_Implementation(EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	if (EventType == EGameplayCueEvent::Executed)
	{
		ExecuteDamageCosmetics(Parameters);
	}	
}

void UNinjaCombatManagerComponent::GameplayCue_Combat_Death_Implementation(const EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters)
{
	if (EventType == EGameplayCueEvent::Executed)
	{
		ExecuteDamageCosmetics(Parameters);
	}
}

FDamageOutcomeContext UNinjaCombatManagerComponent::ExecuteDamageOutcomes(const FDamageEntry& DamageEntry)
{
	FDamageOutcomeContext OutcomeContext(DamageEntry);
	if (IsValid(DamageData))
	{
		for (const UNinjaCombatDamageOutcome* Outcome : DamageData->DamageOutcomes)
		{
			if (!IsValid(Outcome))
			{
				continue;
			}

			Outcome->Execute(this, OutcomeContext);
			if (OutcomeContext.bStopProcessing)
			{
				break;
			}
		}
	}

	return OutcomeContext;
}

void UNinjaCombatManagerComponent::ExecuteDamageCosmetics(const FGameplayCueParameters& Parameters)
{
	if (IsValid(DamageData))
	{
		for (const UNinjaCombatDamageCosmetics* Cosmetics : DamageData->DamageCosmetics)
		{
			if (IsValid(Cosmetics))
			{
				Cosmetics->HandleDamage(this, Parameters);	
			}
		}
	}
}

void UNinjaCombatManagerComponent::EnterKnockDownState_Implementation()
{
	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(GetOwner());
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		return;
	}

	if (Execute_IsDead(DamageManager) || Execute_IsKnockedDown(DamageManager))
	{
		return;
	}

	if (OwnerHasAuthority() || OwnerIsLocallyControlled())
	{
		bIsKnockedDown = true;
		OnRep_IsKnockedDown(false);
	}
}

void UNinjaCombatManagerComponent::EnterDeathState_Implementation()
{
	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(GetOwner());
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager) || Execute_IsDead(DamageManager))
	{
		return;		
	}
	
	if (OwnerHasAuthority() || OwnerIsLocallyControlled())
	{
		bIsDead = true;
		OnRep_IsDead();
	}
}

void UNinjaCombatManagerComponent::StartDying_Implementation()
{
	if (IsValid(DamageData) && DamageData->LifespanOnDeath > 0.f)
	{
		const float TimeLimit = DamageData->DeathTimeLimit;
		GetWorld()->GetTimerManager().SetTimer(DeathTimerHandle,this, &ThisClass::FinishDyingWrapper, TimeLimit);
	}
	
	const ACharacter* CharacterOwner = Cast<ACharacter>(GetOwner());
	if (IsValid(CharacterOwner))
	{
		CharacterOwner->GetCapsuleComponent()->CanCharacterStepUpOn = ECB_Yes;
		CharacterOwner->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		CharacterOwner->GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		
		StopCharacterMovement();
	}

	DynamicOwnerStartedDying.Broadcast(GetOwner());
	OnOwnerStartedDying.Broadcast(GetOwner());
}

void UNinjaCombatManagerComponent::FinishDyingWrapper()
{
	Execute_FinishDying(this);
}

void UNinjaCombatManagerComponent::StopCharacterMovement()
{
	ACharacter* CharacterOwner = Cast<ACharacter>(GetOwner());
	if (IsValid(CharacterOwner))
	{
		UCharacterMovementComponent* CharacterMovement = CharacterOwner->GetCharacterMovement();
		if (IsValid(CharacterMovement))
		{
			CharacterMovement->StopMovementImmediately();
			CharacterMovement->DisableMovement();
			CharacterMovement->SetComponentTickEnabled(false);
		}

		// Prevents network smoothing from moving the actor.
		CharacterOwner->SetReplicateMovement(false);
	}
}

void UNinjaCombatManagerComponent::FinishDying_Implementation()
{
	// Death Abilities will deliberately call this when they end their execution.
	//
	// However, we can be here from a timer call most likely because the death ability has a looping animation,
	// in which case, the Death Ability will be deliberately canceled soon. Ensure this executes only once.
	//
	if (bFinishDyingStarted) return;
	bFinishDyingStarted = true;
	
	// This might have been called from the ability, even if we have a timer.
	// Make sure to clear it if active, so this function won't ever be called twice.
	//
	GetWorld()->GetTimerManager().ClearTimer(DeathTimerHandle);
	DeathTimerHandle.Invalidate();
	
	StopCharacterMovement();	
	
	APawn* PawnOwner = Cast<APawn>(GetOwner());
	if (IsValid(PawnOwner))
	{
		PawnOwner->DetachFromControllerPendingDestroy();
	}
	
	USkeletalMeshComponent* Mesh = ICombatSystemInterface::Execute_GetCombatMesh(GetOwner());
	if (IsValid(Mesh))
	{
		Mesh->bPauseAnims = bShouldPauseAnimations;
		TryEnableRagdollPhysics();
	}
	
	// Cancel all abilities at the end, especially since we might still have passive 
	// abilities executing, and the death ability might have a looping montage.
	//
	UAbilitySystemComponent* AbilitySystemComponent = GetCachedAbilitySystemComponent();
	if (IsValid(AbilitySystemComponent))
	{
		AbilitySystemComponent->CancelAllAbilities();
	}
	
	// The "Destroy" functionality is wrapped in the UFUNCTION, so we can make sure all
	// abilities are finished and there's no lock in the ability array.
	//
	// In some cases, depending on how Abilities are set up and ending, we may need to
	// wait a frame or two before they all end, which is why we are wrapping this function
	// into a timer-friendly/non-interface one.
	//
	SafelyDestroyOwner();
}

void UNinjaCombatManagerComponent::SafelyDestroyOwner()
{
	UAbilitySystemComponent* AbilitySystemComponent = GetCachedAbilitySystemComponent();
	if (IsValid(AbilitySystemComponent))
	{
		int32 ActiveAbilities = 0;
		TArray<FGameplayAbilitySpecHandle> AbilityHandles;
		AbilitySystemComponent->GetAllAbilities(AbilityHandles);
		for (const FGameplayAbilitySpecHandle& Handle : AbilityHandles)
		{
			const FGameplayAbilitySpec* Spec = AbilitySystemComponent->FindAbilitySpecFromHandle(Handle);
			if (Spec->IsActive())
			{
				++ActiveAbilities;
			}
		}

		if (ActiveAbilities > 0)
		{
			COMBAT_LOG_ARGS(Verbose, "Postponing death flow, %d abilities left...", ActiveAbilities);
			GetWorld()->GetTimerManager().SetTimerForNextTick(this, &ThisClass::SafelyDestroyOwner);
		}
		else
		{
			if (OwnerHasAuthority())
			{
				AbilitySystemComponent->DestroyActiveState();
			}

			DynamicOwnerFinishedDying.Broadcast(GetOwner());
			OnOwnerFinishedDying.Broadcast(GetOwner());
			
			const float LifespanOnDeath = IsValid(DamageData) ? DamageData->LifespanOnDeath : 0.f;
			if (LifespanOnDeath > 0.f)
			{
				COMBAT_LOG_ARGS(Log, "Finished death flow. Setting lifespan to %f.", LifespanOnDeath);
				GetOwner()->SetLifeSpan(LifespanOnDeath);
			}
			else
			{
				COMBAT_LOG(Log, "Finished death flow. Destroying actor.");
				GetOwner()->Destroy();	
			}
		}
	}
}

void UNinjaCombatManagerComponent::TryEnableRagdollPhysics()
{
	if (OwnerHasAuthority())
	{
		if (IsValid(DamageData) && DamageData->bEnableRagdollOnDeath && !bIsRagdoll)
		{
			bIsRagdoll = true;
			OnRep_IsRagdoll();
		}	
	}
}

void UNinjaCombatManagerComponent::EnableRagdollPhysics_Implementation()
{
	if (!bFinishedSettingRagdoll)
	{
		USkeletalMeshComponent* Mesh = ICombatSystemInterface::Execute_GetCombatMesh(GetOwner());
		if (IsValid(Mesh))
		{
			Mesh->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
			Mesh->SetEnablePhysicsBlending(true);
			Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
			Mesh->SetAllBodiesSimulatePhysics(true);
    	
			static const FName CollisionProfileName(TEXT("Ragdoll"));
			Mesh->SetCollisionProfileName(CollisionProfileName);
			
			bFinishedSettingRagdoll = true;
		}	
	}
}

bool UNinjaCombatManagerComponent::IsDeathAbilityActive() const
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromOwner();
	if (!IsValid(AbilitySystemComponent))
	{
		return false;
	}
	
	TArray<FGameplayAbilitySpecHandle> DeathAbilities;
	
	AbilitySystemComponent->FindAllAbilitiesMatchingQuery(DeathAbilities, DeathAbilityQuery);
	const bool HasActiveDeathAbility = DeathAbilities.ContainsByPredicate([AbilitySystemComponent](const FGameplayAbilitySpecHandle& SpecHandle)
	{
		if (SpecHandle.IsValid())
		{
			return false;
		}
				
		const FGameplayAbilitySpec* AbilitySpec = AbilitySystemComponent->FindAbilitySpecFromHandle(SpecHandle);
		if (AbilitySpec == nullptr)
		{
			return false;
		}
				
		return AbilitySpec->ActiveCount > 0;
	});
	
	return HasActiveDeathAbility;
}

bool UNinjaCombatManagerComponent::IsBlocking_Implementation() const
{
	return bIsBlocking || HasGameplayTag(Tag_Combat_State_Blocking);
}

bool UNinjaCombatManagerComponent::IsInvulnerable_Implementation() const
{
	return bIsInvulnerable || HasGameplayTag(Tag_Combat_State_Invulnerable);
}

bool UNinjaCombatManagerComponent::IsStaggered_Implementation() const
{
	return bIsStaggered || HasGameplayTag(Tag_Combat_State_Staggered);
}

bool UNinjaCombatManagerComponent::IsKnockedDown_Implementation() const
{
	return bIsKnockedDown || HasGameplayTag(Tag_Combat_State_KnockedDown);
}

bool UNinjaCombatManagerComponent::IsDead_Implementation() const
{
	return bIsDead || HasGameplayTag(Tag_Combat_State_Dead);
}

bool UNinjaCombatManagerComponent::InParryAttackerWindow_Implementation() const
{
	return bInParryVictimWindow || HasGameplayTag(Tag_Combat_State_Parry_Attacker);
}

bool UNinjaCombatManagerComponent::InParryVictimWindow_Implementation() const
{
	return bInParryVictimWindow || HasGameplayTag(Tag_Combat_State_Parry_Victim);
}

bool UNinjaCombatManagerComponent::InRiposteWindow_Implementation() const
{
	return bInRiposteWindow || HasGameplayTag(Tag_Combat_Opportunity_Riposte);
}

const UNinjaCombatDamageDataAsset* UNinjaCombatManagerComponent::GetDamageData_Implementation() const
{
	return DamageData;
}

void UNinjaCombatManagerComponent::OnRep_CombatTarget(AActor* OldCombatTarget)
{
	// Make sure that we are only broadcasting actual changes between current and old targets.
	// Otherwise, if we are predicting the local client, we could potentially broadcast twice.
	//
	if (CombatTarget == OldCombatTarget)
	{
		return;
	}
	
	UActorComponent* OldTargetComponent = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(OldCombatTarget);
	if (IsValid(OldTargetComponent))
	{
		DetachTargetLockActor();
		Execute_ClearTargetingSource(OldTargetComponent, GetOwner());
	}

	UActorComponent* NewTargetComponent = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(CombatTarget);
	if (IsValid(NewTargetComponent))
	{
		AttachTargetLockActor();
		Execute_ReceiveTargetingSource(NewTargetComponent, GetOwner());
	}

	const bool bShouldTick = ShouldRotateToTarget();
	SetComponentTickEnabled(bShouldTick);

	UActorComponent* Component = GetAndCacheTargetManager();
	OnCombatTargetChanged.Broadcast(Component, CombatTarget, OldCombatTarget);
}

void UNinjaCombatManagerComponent::OnRep_IsBlocking(const bool bWasBlocking)
{
	if (bWasBlocking != bIsBlocking)
	{
		UActorComponent* Component = GetAndCacheDefenseManager();
		DynamicBlockingStateChanged.Broadcast(Component, bIsBlocking);
		OnBlockingStateChanged.Broadcast(Component, bWasBlocking);	
	}
}

void UNinjaCombatManagerComponent::OnRep_IsInvulnerable(const bool bWasInvulnerable)
{
	if (bWasInvulnerable != bIsInvulnerable)
	{
		UActorComponent* Component = GetAndCacheDefenseManager();
		DynamicInvulnerabilityStateChanged.Broadcast(Component, bIsInvulnerable);
		OnInvulnerabilityStateChanged.Broadcast(Component, bIsInvulnerable);	
	}
}

void UNinjaCombatManagerComponent::OnRep_IsStaggered(const bool bWasStaggered)
{
	if (bWasStaggered != bIsStaggered)
	{
		UActorComponent* Component = GetAndCacheDamageManager();
		DynamicStaggerStateChanged.Broadcast(Component, bIsStaggered);
		OnStaggeredStateChanged.Broadcast(Component, bIsStaggered);
	}
}

void UNinjaCombatManagerComponent::OnRep_IsStrafing(const bool bWasStrafing)
{
	if (bWasStrafing != bIsStrafing)
	{
		OnStrafingStateChanged.Broadcast(bIsStrafing);
		DynamicStrafingStateChanged.Broadcast(bIsStrafing);
	}
}

void UNinjaCombatManagerComponent::OnRep_IsKnockedDown(const bool bWasKnockedDown)
{
	if (bWasKnockedDown != bIsKnockedDown)
	{
		UActorComponent* Component = GetAndCacheDamageManager();
		OnKnockedDownStateChanged.Broadcast(Component, bIsKnockedDown);
		DynamicKnockedDownStateChanged.Broadcast(Component, bIsKnockedDown);
	}
}

void UNinjaCombatManagerComponent::OnRep_InParryAttackerWindow(const bool bWasInParryAttackerWindow)
{
	if (bWasInParryAttackerWindow != bInParryAttackerWindow)
	{
		UActorComponent* Component = GetAndCacheParryManager();
		DynamicParryAttackerWindowChanged.Broadcast(Component, bInParryAttackerWindow);
		OnParryVictimWindowChanged.Broadcast(Component, bInParryAttackerWindow);
	}	
}

void UNinjaCombatManagerComponent::OnRep_InParryVictimWindow(const bool bWasInParryVictimWindow)
{
	if (bWasInParryVictimWindow != bInParryVictimWindow)
	{
		UActorComponent* Component = GetAndCacheParryManager();
		DynamicParryVictimWindowChanged.Broadcast(Component, bInParryVictimWindow);
		OnParryVictimWindowChanged.Broadcast(Component, bInParryVictimWindow);
	}
}

void UNinjaCombatManagerComponent::OnRep_InRiposteWindow(const bool bWasInRiposteWindow)
{
	if (bWasInRiposteWindow != bInRiposteWindow)
	{
		UActorComponent* Component = GetAndCacheParryManager();
		DynamicRiposteWindowChanged.Broadcast(Component, bInRiposteWindow);
		OnRiposteWindowChanged.Broadcast(Component, bInRiposteWindow);
	}	
}

void UNinjaCombatManagerComponent::OnRep_IsRagdoll()
{
	if (bIsRagdoll)
	{ 
		Execute_EnableRagdollPhysics(this);
	}
}

void UNinjaCombatManagerComponent::OnRep_IsDead()
{
	if (OwnerHasAuthority() || OwnerIsLocallyControlled())
	{
		UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponentFromOwner();
		if (IsValid(AbilitySystemComponent) && !IsDeathAbilityActive())
		{
			const FGameplayTag DamageEventTag = Tag_Combat_Event_Death;
			FGameplayEventData* Payload = new FGameplayEventData();
			
			Payload->EventTag = DamageEventTag;
			Payload->Target = GetOwner();
			
			TOptional<FDamageEntry> FatalDamageOp = DamageTakenList.GetFatalDamage();
			if (FatalDamageOp.IsSet())
			{
				const FDamageEntry& FatalDamageEntry = FatalDamageOp.GetValue();
				Payload->EventMagnitude = CalculateHitReactionMagnitude(FatalDamageEntry);
				Payload->Instigator = FatalDamageEntry.EffectContext.GetInstigator();
				Payload->ContextHandle = FatalDamageEntry.EffectContext;
				Payload->InstigatorTags = FatalDamageEntry.CapturedSourceTags;
				Payload->TargetTags = FatalDamageEntry.CapturedTargetTags;				
			}
			
			AbilitySystemComponent->HandleGameplayEvent(DamageEventTag, Payload);
		}
	}
	
	Execute_StartDying(this);
}

void UNinjaCombatManagerComponent::Server_SetCombatTarget_Implementation(AActor* NewCombatTarget)
{
	Execute_SetCombatTarget(this, NewCombatTarget);
}

bool UNinjaCombatManagerComponent::Server_SetCombatTarget_Validate(AActor* NewCombatTarget)
{
	return true;
}

#if WITH_EDITOR
EDataValidationResult UNinjaCombatManagerComponent::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	if (!IsValid(DefenseData))
	{
		const FText Message = NSLOCTEXT("CombatManager", "MissingMitigationData", "Mitigation Data must be set!");
		Result = EDataValidationResult::Invalid;
		Context.AddMessage(EMessageSeverity::Error, Message);
	}
	
	if (!IsValid(DamageData))
	{
		const FText Message = NSLOCTEXT("CombatManager", "MissingDamageData", "Damage Data must be set!");
		Result = EDataValidationResult::Invalid;
		Context.AddMessage(EMessageSeverity::Error, Message);
	}	
	
	return Result;
}
#endif
