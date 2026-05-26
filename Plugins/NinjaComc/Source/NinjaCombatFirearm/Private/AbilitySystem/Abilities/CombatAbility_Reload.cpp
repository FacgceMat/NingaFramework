// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Abilities/CombatAbility_Reload.h"

#include "NinjaCombatFirearmFunctionLibrary.h"
#include "NinjaCombatFirearmTags.h"
#include "NinjaCombatTags.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystem/Effects/CombatEffect_Reloading.h"
#include "AbilitySystem/Providers/Animation/AnimationProvider_Reload.h"
#include "AbilitySystem/Tasks/AbilityTask_PlayCombatAnimationWithScheduledEvents.h"
#include "Animation/AnimMontage.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Data/NinjaCombatFirearmDataAsset.h"
#include "Interfaces/Components/CombatAmmoStorageInterface.h"

UCombatAbility_Reload::UCombatAbility_Reload(const FObjectInitializer& ObjectInitializer) 
	: Super(ObjectInitializer
		.SetDefaultSubobjectClass<UAnimationProvider_Reload>(AnimationProviderName))
{
	FGameplayTagContainer InitialTags;
	InitialTags.AddTagFast(Tag_Combat_Ability_Reload);
	SetInitialTags(InitialTags);
	
	bPlayMontageWhenActivated = false;
	bMatchAnimationEnd = true;
	ReloadPolicy = ECombatReloadTrigger::GameplayEvent;
	AnimationTaskClass = UAbilityTask_PlayCombatAnimationWithScheduledEvents::StaticClass();
	ReloadingEffectClass = UCombatEffect_Reloading::StaticClass();
	NetSecurityPolicy = EGameplayAbilityNetSecurityPolicy::ServerOnlyTermination;
}

UActorComponent* UCombatAbility_Reload::GetAmmoStorage() const
{
	return UNinjaCombatFirearmFunctionLibrary::GetAmmoStorageComponent(GetAvatarActorFromActorInfo());
}

int32 UCombatAbility_Reload::GetDesiredAmmoForReload() const
{
	if (!IsValid(FirearmComponent))
	{
		return 0;
	}
	
	const int32 AmmoLimit = FirearmComponent->GetAmmoLimit(); 
	const int32 CurrentAmmo = FirearmComponent->GetCurrentAmmo();
	return FMath::Max(AmmoLimit - CurrentAmmo, 0);
}

int32 UCombatAbility_Reload::GetAvailableAmmoForReload() const
{
	if (!IsValid(FirearmComponent))
	{
		return 0;
	}
	
	const UActorComponent* AmmoStorage = GetAmmoStorage();
	if (!UNinjaCombatFirearmFunctionLibrary::IsValidAmmoStorageComponent(AmmoStorage))
	{
		return 0;
	}
	
	return ICombatAmmoStorageInterface::Execute_GetAvailableAmmo(AmmoStorage, FirearmComponent->GetAmmoQuery());
}

void UCombatAbility_Reload::ActivateAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const FGameplayEventData* TriggerEventData)
{
	const UActorComponent* AmmoStorage = GetAmmoStorage();
	if (!UNinjaCombatFirearmFunctionLibrary::IsValidAmmoStorageComponent(AmmoStorage))
	{
		K2_CancelAbility();
		return;
	}
	
	Super::ActivateAbility(Handle, ActorInfo, ActivationInfo, TriggerEventData);
	if (!IsValid(RangedWeapon) || !IsValid(FirearmComponent))
	{
		K2_CancelAbility();
		return;
	}

	if (GetDesiredAmmoForReload() <= 0 || GetAvailableAmmoForReload() <= 0)
	{
		K2_CancelAbility();
		return;
	}
	
	if (!FirearmComponent->BuildReloadPlan(ReloadPlan) || ReloadPlan.TotalLoopsPlanned <= 0)
	{
		K2_CancelAbility();
		return;
	}

	RemainingLoops = ReloadPlan.TotalLoopsPlanned;
	AmmoGrantedSoFar = 0;
	bReloadCompleted = false;
	
	PlayAnimationMontage();
	
	if (ReloadPolicy == ECombatReloadTrigger::AbilityStarts)
	{
		HandleReloadLoop();
	}
	if (ReloadPolicy == ECombatReloadTrigger::GameplayEvent)
	{
		ReloadEventTask = InitializeEventTask(Tag_Combat_Event_Reload);
		ReloadEventTask->ReadyForActivation();	
	}
}

void UCombatAbility_Reload::HandleEventReceived_Implementation(const FGameplayEventData Payload)
{
	if (Payload.EventTag == Tag_Combat_Event_Reload)
	{
		HandleReloadLoop();
	}
}

void UCombatAbility_Reload::HandleReloadLoop()
{
	if (bReloadCompleted || RemainingLoops <= 0)
	{
		return;
	}

	if (HasAuthority(&CurrentActivationInfo))
	{
		const int32 RemainingAmmo = ReloadPlan.TotalAmmoToGrant - AmmoGrantedSoFar;
		const int32 AmmoThisLoop = FMath::Min(ReloadPlan.AmmoPerLoop, RemainingAmmo);
		
		if (AmmoThisLoop > 0)
		{
			const FGameplayTagQuery AmmoQuery = FirearmComponent->GetAmmoQuery();
			UActorComponent* AmmoStorage = GetAmmoStorage();

			const int32 Taken = ICombatAmmoStorageInterface::Execute_TakeAmmo(AmmoStorage, AmmoQuery, AmmoThisLoop);
			if (Taken > 0)
			{
				const int32 NewAmmo = FirearmComponent->GetCurrentAmmo() + Taken;
				FirearmComponent->SetAuthoritativeAmmo(NewAmmo);
				AmmoGrantedSoFar += Taken;
			}
			else
			{
				HandleReloadCompleted();
				return;
			}
		}
	}

	--RemainingLoops;
	if (RemainingLoops <= 0)
	{
		HandleReloadCompleted();
	}
}

void UCombatAbility_Reload::HandleReloadCompleted()
{
	if (bReloadCompleted)
	{
		return;
	}

	bReloadCompleted = true;

	const UNinjaCombatFirearmDataAsset* FirearmData = FirearmComponent ? FirearmComponent->GetFirearmData() : nullptr;
	if (!FirearmData)
	{
		K2_EndAbility();
		return;
	}

	// Only incremental reloads support early animation exit.
	if (FirearmData->ReloadMode == ECombatFirearmReloadTrigger::Single && FirearmData->ReloadEndSection != NAME_None)
	{
		const FName CurrentName = FirearmData->ReloadLoopSection;
		const FName NextName = FirearmData->ReloadEndSection;
		SetNextSection(CurrentName, NextName);
		return;
	}

	K2_EndAbility();
}

void UCombatAbility_Reload::EndAbility(const FGameplayAbilitySpecHandle Handle,
	const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo,
	const bool bReplicateEndAbility, const bool bWasCancelled)
{
	FinishLatentTask(ReloadEventTask);
	if (IsValid(FirearmComponent) && IsPredictingClient())
	{
		FirearmComponent->EvaluateAmmoReconciliation();
	}
	
	if (ReloadingStateHandle.IsValid())
	{
		BP_RemoveGameplayEffectFromOwnerWithHandle(ReloadingStateHandle);
		ReloadingStateHandle.Invalidate();
	}	
	
	bReloadCompleted = false;
	RemainingLoops = 0;
	AmmoGrantedSoFar = 0;
	
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UCombatAbility_Reload::OnAnimationStarted_Implementation()
{
	Super::OnAnimationStarted_Implementation();
	if (IsValid(ReloadingEffectClass) && !ReloadingStateHandle.IsValid())
	{
		FGameplayEffectSpecHandle SpecHandle;
		if (CreateSpecHandle(ReloadingEffectClass, SpecHandle))
		{
			ReloadingStateHandle = K2_ApplyGameplayEffectSpecToOwner(SpecHandle);
		}
	}
}
