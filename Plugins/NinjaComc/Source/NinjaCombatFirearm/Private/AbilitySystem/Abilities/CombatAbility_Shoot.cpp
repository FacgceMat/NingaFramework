// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_Shoot.h"

#include "AbilitySystemComponent.h"
#include "GameplayCueManager.h"
#include "NinjaCombatFirearmTags.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatSettings.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/CombatAbilityTargeting_Shot.h"
#include "AbilitySystem/Effects/CombatEffect_Shooting.h"
#include "AbilitySystem/Interfaces/CombatEffectContextProxyInterface.h"
#include "AbilitySystem/Providers/NinjaCombatAnimationProvider.h"
#include "AbilitySystem/Providers/Animation/AnimationProvider_Shoot.h"
#include "AbilitySystem/Tasks/AbilityTask_FireHitScan.h"
#include "AbilitySystem/Tasks/AbilityTask_FireProjectile.h"
#include "AbilitySystem/Types/FGameplayAbilityTargetData_ShotHit.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Data/NinjaCombatFirearmDataAsset.h"
#include "GameFramework/NinjaCombatAim.h"

class UAnimationProvider_Shoot;

UCombatAbility_Shoot::UCombatAbility_Shoot(const FObjectInitializer& ObjectInitializer) 
	: Super(ObjectInitializer
		.SetDefaultSubobjectClass<UAnimationProvider_Shoot>(AnimationProviderName))
{
	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_Shoot);
	SetInitialTags(InitialTags);

	bPlayMontageWhenActivated = false;
	bMatchAnimationEnd = true;
	bGeneratedTargetData = false;
	
	AnimationTrigger = EShootAbilityAnimationTrigger::BlendedIn;
	ShootingEffectClass = UCombatEffect_Shooting::StaticClass();
	
	FAbilityTriggerData& EventTrigger = AbilityTriggers.AddDefaulted_GetRef();
	EventTrigger.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
	EventTrigger.TriggerTag = Tag_Combat_Event_OpenFire;	
}

bool UCombatAbility_Shoot::CanActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags,
	const FGameplayTagContainer* TargetTags, FGameplayTagContainer* OptionalRelevantTags) const
{
	return Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags)
		&& !IsValid(FireWeaponTask);
}

void UCombatAbility_Shoot::PrepareToFire(const bool bFirstShot)
{
	if (!bFirstShot)
	{
		if (IsValid(AnimationTask) && AnimationTask->IsActive())
		{
			const FName ShootSectionName = AnimationProvider->GetSectionName(this);
			MoveToSection(ShootSectionName);
		}
	}
}

void UCombatAbility_Shoot::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	
	if (!IsValid(RangedWeapon) || !IsValid(FirearmComponent))
	{
		K2_CancelAbility();
		return;
	}
	
	const TSubclassOf<UAbilityTask_FireWeapon> FireWeaponTaskClass = GetFireWeaponTaskClass();
	if (!FireWeaponTaskClass)
	{
		K2_CancelAbility();
		return;
	}
	
	PlayAnimationMontage();	
}

TSubclassOf<UAbilityTask_FireWeapon> UCombatAbility_Shoot::GetFireWeaponTaskClass_Implementation() const
{
	TSubclassOf<UAbilityTask_FireWeapon> TaskClass = nullptr;
	
	if (IsValid(FirearmComponent) && IsValid(FirearmComponent->GetFirearmData()))
	{
		switch (FirearmComponent->GetFirearmData()->Implementation)
		{
		case EShootAbilityImplementation::HitScan:
			TaskClass = UAbilityTask_FireHitScan::StaticClass();
			break;
		case EShootAbilityImplementation::Projectile:
			TaskClass = UAbilityTask_FireProjectile::StaticClass();
			break;
		}
	}

	return TaskClass;
}

void UCombatAbility_Shoot::OnAnimationStarted_Implementation()
{
	if (AnimationTrigger == EShootAbilityAnimationTrigger::Started)
	{
		InitializeTaskAndOpenFire();	
	}
}

void UCombatAbility_Shoot::OnAnimationBlendedIn_Implementation()
{
	if (AnimationTrigger == EShootAbilityAnimationTrigger::BlendedIn)
	{
		InitializeTaskAndOpenFire();	
	}
}

void UCombatAbility_Shoot::InitializeTaskAndOpenFire()
{
	// Create local scoped copies, because we CAN be cancelled externally, which would clear
	// these values. If they are valid when the function starts, then we need to go all the way.
	//
	AActor* LocalRangedWeapon = RangedWeapon;
	UNinjaCombatFirearmComponent* LocalFirearmComponent = FirearmComponent;	
	UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponentFromActorInfo();
	
	AActor* LocalEffectCauser = IsValid(LocalFirearmComponent) ? LocalFirearmComponent->GetOwner() : nullptr;
	const UNinjaCombatAim* Aim = IsValid(LocalFirearmComponent) ? LocalFirearmComponent->GetAim() : nullptr;
	
	if (!IsValid(AbilityComponent) || !IsValid(LocalRangedWeapon) || !IsValid(LocalFirearmComponent) || !IsValid(LocalEffectCauser) || !IsValid(Aim))
	{
		COMBAT_LOG_ARGS(Warning, 
			"Missing prerequisites for the Fire Weapon Task: ASC: %s, RangedWeapon: %s, FirearmComponent: %s, Aim: %s", 
			*GetNameSafe(AbilityComponent), *GetNameSafe(LocalRangedWeapon), *GetNameSafe(LocalFirearmComponent), *GetNameSafe(Aim)
		);
		return;
	}
	
	if (!IsValid(FireWeaponTask))
	{
		const TSubclassOf<UAbilityTask_FireWeapon> TaskClass = GetFireWeaponTaskClass();
		check(TaskClass);
	
		const bool bIsPredicted = !HasAuthority(&CurrentActivationInfo) && CurrentActivationInfo.GetActivationPredictionKey().IsValidKey();
		
		FireWeaponTask = UAbilityTask_FireWeapon::FireWeapon(TaskClass, this, LocalRangedWeapon, LocalFirearmComponent);
		FireWeaponTask->OnWeaponFired.AddDynamic(this, &ThisClass::HandleFireWeaponEvent);
		FireWeaponTask->SetPredicted(bIsPredicted);
		FireWeaponTask->SetDebugMode(bEnableDebug);
		FireWeaponTask->ReadyForActivation();
	}
	
	if (IsValid(ShootingEffectClass) && !ShootingStateHandle.IsValid())
	{
		FGameplayEffectSpecHandle SpecHandle;
		if (CreateSpecHandle(ShootingEffectClass, SpecHandle))
		{
			ShootingStateHandle = K2_ApplyGameplayEffectSpecToOwner(SpecHandle);
			const bool bWasSuccessfullyApplied = ShootingStateHandle.WasSuccessfullyApplied();
			
			COMBAT_LOG_FIREARM(Verbose, "%s Shooting GE for %s.", 
				bWasSuccessfullyApplied ? TEXT("Applied") : TEXT("Failed to apply"),
				HasAuthority(&CurrentActivationInfo) ? TEXT("auth") : CurrentActorInfo->IsLocallyControlled() ? TEXT("local player") : TEXT("simulated client"));
		}
	}
	
	FGameplayCueParameters Params;
	Params.SourceObject = LocalFirearmComponent;
	Params.Instigator = AbilityComponent->GetAvatarActor();
	Params.EffectCauser = LocalEffectCauser;

	const bool bIsLocallyControlled = CurrentActorInfo->IsLocallyControlled();
	FScopedPredictionWindow Prediction(AbilityComponent, bIsLocallyControlled);
	AbilityComponent->AddGameplayCue(Tag_GameplayCue_Combat_Firearm_Muzzle, Params);
}

void UCombatAbility_Shoot::HandleFireWeaponEvent_Implementation(const EFireWeaponResult Event, const int32 ShotIndex, const bool bSucceeded, const TArray<FFireRequestResult>& Results)
{
	switch (Event)
	{
		case EFireWeaponResult::ShotFired:
		{
			// Always process the shot that already happened.
			if (bSucceeded)
			{
				bGeneratedTargetData = true;
				HandleTargetsFound(ShotIndex, Results);
			}

			// After handling the shot, decide whether to stop.
			if (!IsValid(FirearmComponent) || !FirearmComponent->WantsToFire())
			{
				CeaseFire();
			}

			break;
		}
		case EFireWeaponResult::FireEnded:	
		case EFireWeaponResult::Failed:
			K2_EndAbility();
			break;
	}
}

void UCombatAbility_Shoot::HandleTargetsFound(const int32 ShotIndex, const TArray<FFireRequestResult>& Results)
{
	if (!IsValid(FirearmComponent))
	{
		return;
	}
	
	FGameplayEffectSpecHandle SpecHandle;
	if (Results.IsEmpty() || !CreateSpecHandle(FirearmComponent->GetDamageEffectClass(), SpecHandle))
	{
		return;
	}
	
	UCombatAbilityTargeting_Shot::FWeaponFireContext ShotContext;
	ShotContext.ShotIndex = ShotIndex;
	ShotContext.AbilitySpecHandle = GetCurrentAbilitySpecHandle();
	ShotContext.PredictionKey = CurrentActivationInfo.GetActivationPredictionKey();
	ShotContext.bIsLocallyControlled = CurrentActorInfo->IsLocallyControlled();
	ShotContext.bIsAuthority = HasAuthority(&CurrentActivationInfo);
	
	ExecuteTracerCueLocally(Results);
	
	FGameplayAbilityTargetDataHandle TargetData = UCombatAbilityTargeting_Shot::Execute(this, ShotContext, Results);
	if (TargetData.Num() == 0)
	{
		return;
	}
	
	for (int32 Idx = 0; Idx < TargetData.Num(); ++Idx)
	{
		FGameplayAbilityTargetData* Entry = TargetData.Get(Idx);
		if (Entry)
		{
			FGameplayEffectSpec* PerEntrySpec = new FGameplayEffectSpec(*SpecHandle.Data.Get());
			FGameplayEffectSpecHandle PerEntrySpecHandle = FGameplayEffectSpecHandle(PerEntrySpec);
			
			if (Entry->HasHitResult())
			{
				FGameplayEffectContextHandle PerEntryContextHandle = PerEntrySpecHandle.Data.Get()->GetContext().Duplicate();
				PerEntryContextHandle.AddHitResult(*Entry->GetHitResult(), true);
				ApplyNearBlastDataToContext(Entry, PerEntryContextHandle);
				PerEntrySpecHandle.Data.Get()->SetContext(PerEntryContextHandle);
			}
			
			const TArray<FActiveGameplayEffectHandle>& Handles = Entry->ApplyGameplayEffectSpec(*PerEntrySpecHandle.Data.Get());
			if (Handles.Num() > 0)
			{
				COMBAT_LOG_FIREARM(VeryVerbose, "Applied shoot GE to %d target(s). Received %d handles.", Entry->GetActors().Num(), Handles.Num());
				continue;
			}

			// We did not hit a target with an ASC so we need to apply the cue ourselves.
			const FHitResult* Hit = Entry->GetHitResult();
			if (Hit)
			{
				FGameplayEffectContextHandle ContextHandle = PerEntrySpecHandle.Data.Get()->GetContext();
				if (ShotContext.bIsLocallyControlled)
				{
					FirearmComponent->ExecuteHitCueLocally(ContextHandle);
				}
				else if (ShotContext.bIsAuthority)
				{
					FirearmComponent->Multicast_WorldHitCue(ContextHandle);
				}
			}
		}
	}
}

void UCombatAbility_Shoot::ApplyNearBlastDataToContext(FGameplayAbilityTargetData* Entry, FGameplayEffectContextHandle& PerEntryHandle) const
{
	const ICombatEffectContextProxyInterface* Proxy = GetDefault<UNinjaCombatSettings>()->GetDefaultEffectContextProxy();
	const FGameplayAbilityTargetData_ShotHit* ShotTargetData = static_cast<FGameplayAbilityTargetData_ShotHit*>(Entry);
	if (Proxy && ShotTargetData)
	{
		const bool bIsNearBlast = ShotTargetData->bNearBlast;
		Proxy->SetFromNearBlast(PerEntryHandle.Get(), bIsNearBlast);
	}
}

void UCombatAbility_Shoot::ExecuteTracerCueLocally(const TArray<FFireRequestResult>& Results) const
{
	if (CurrentActorInfo->IsLocallyControlled())
	{
		const UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponentFromActorInfo();
		if (IsValid(AbilityComponent))
		{
			for (const FFireRequestResult& Result : Results)
			{
				FGameplayCueParameters CueParams;
				CueParams.Location = Result.GetTraceEnd();
				CueParams.SourceObject = FirearmComponent;
				CueParams.Instigator = AbilityComponent->GetAvatarActor();
				CueParams.EffectCauser = FirearmComponent->GetOwner();
				CueParams.Normal = Result.AimRotation.Vector();
				CueParams.RawMagnitude = Result.PelletId;
				UNinjaCombatFunctionLibrary::ExecuteGameplayCueLocally(AbilityComponent->GetOwnerActor(), Tag_GameplayCue_Combat_Firearm_Tracer, CueParams);
			}
		}
	}
}

void UCombatAbility_Shoot::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	CeaseFire();
	
	if (bGeneratedTargetData)
	{
		UAbilitySystemComponent* ASC = GetAbilitySystemComponentFromActorInfo();
		if (IsValid(ASC))
		{
			// Eventually we'll consume data per hit, once we implement server validation per hit.
			ASC->ConsumeClientReplicatedTargetData(Handle, ActivationInfo.GetActivationPredictionKey());
		}
	}

	bGeneratedTargetData = false;
	FireWeaponTask = nullptr;
	
	if (IsValid(FirearmComponent))
	{
		FirearmComponent->NotifyShootAbilityEnded();			
	}	
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCombatAbility_Shoot::CeaseFire()
{
	if (IsValid(FirearmComponent))
	{
		if (HasAuthority(&CurrentActivationInfo))
		{
			FirearmComponent->ConfirmCeaseFire();
		}
		else if (CurrentActorInfo->IsLocallyControlled())
		{
			FirearmComponent->ConfirmCeaseFirePredicted();
		}
	}
	
	FinishLatentTask(FireWeaponTask);
	if (ShootingStateHandle.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(ShootingStateHandle);
		ShootingStateHandle.Invalidate();
	}
	
	UAbilitySystemComponent* AbilityComponent = GetAbilitySystemComponentFromActorInfo();
	if (IsValid(AbilityComponent))
	{
		const bool bIsLocallyControlled = CurrentActorInfo->IsLocallyControlled();
		FScopedPredictionWindow Prediction(AbilityComponent, bIsLocallyControlled);
		AbilityComponent->RemoveGameplayCue(Tag_GameplayCue_Combat_Firearm_Muzzle);
	}
}
