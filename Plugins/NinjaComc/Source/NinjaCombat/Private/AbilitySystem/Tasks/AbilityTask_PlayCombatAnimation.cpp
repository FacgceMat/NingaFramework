// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Tasks/AbilityTask_PlayCombatAnimation.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "AbilitySystemLog.h"
#include "NinjaCombatFunctionLibrary.h"
#include "Abilities/GameplayAbility.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Runtime/Launch/Resources/Version.h"
#include "UObject/Package.h"

void UAbilityTask_PlayCombatAnimation::BindToAnimationReady_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationReady.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::BindToAnimationStarted_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationStarted.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::BindToAnimationBlendIn_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationBlendIn.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::BindToAnimationCompleted_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationCompleted.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::BindToAnimationBlendOut_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationBlendOut.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::BindToAnimationCancelled_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationCancelled.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::BindToAnimationInterrupted_Implementation(const FCombatAnimationEventDelegate& Delegate)
{
	OnCombatAnimationInterrupted.AddUnique(Delegate);
}

void UAbilityTask_PlayCombatAnimation::Activate()
{
	OnBlendedIn.AddUniqueDynamic(this, &ThisClass::HandleOriginalAnimationBlendIn);
	OnCompleted.AddUniqueDynamic(this, &ThisClass::HandleOriginalAnimationCompleted);
	OnBlendOut.AddUniqueDynamic(this, &ThisClass::HandleOriginalAnimationBlendOut);
	OnCancelled.AddUniqueDynamic(this, &ThisClass::HandleOriginalAnimationCancelled);
	OnInterrupted.AddUniqueDynamic(this, &ThisClass::HandleOriginalAnimationInterrupted);

	PlayAnimation();
}

void UAbilityTask_PlayCombatAnimation::OnDestroy(const bool bInOwnerFinished)
{
	if (IsValid(Ability))
	{
		Ability->OnGameplayAbilityCancelled.Remove(InterruptedHandle);
		if ((bInOwnerFinished && bStopWhenAbilityEnds) || bAlwaysStopMontageOnDestroy)
		{
			StopPlayingAnimationUsingCombatAnimInstance();
		}
	}

	Super::OnDestroy(bInOwnerFinished);
}

UAbilityTask_PlayCombatAnimation* UAbilityTask_PlayCombatAnimation::CreatePlayCombatAnimationProxy(
	UGameplayAbility* InOwningAbility, const FName InTaskInstanceName, UAnimMontage* InMontageToPlay, float InRate,
	const FName InStartSection, const bool bInStopWhenAbilityEnds, const float InAnimRootMotionTranslationScale,
	const float InStartTimeSeconds, const bool bInAllowInterruptAfterBlendOut, TSubclassOf<UAbilityTask_PlayCombatAnimation> TaskClass)
{
	UAbilitySystemGlobals::NonShipping_ApplyGlobalAbilityScaler_Rate(InRate);

	TaskClass = IsValid(TaskClass) ? TaskClass.Get() : StaticClass();
	
	UAbilityTask_PlayCombatAnimation* Task = NewObject<UAbilityTask_PlayCombatAnimation>(InOwningAbility, TaskClass);
	Task->InitTask(*InOwningAbility, InOwningAbility->GetGameplayTaskDefaultPriority());
	DebugRecordAbilityTaskCreatedByAbility(InOwningAbility);
	
	Task->InstanceName = InTaskInstanceName;
	Task->MontageToPlay = InMontageToPlay;
	Task->Rate = InRate;
	Task->StartSection = InStartSection;
	Task->AnimRootMotionTranslationScale = InAnimRootMotionTranslationScale;
	Task->bStopWhenAbilityEnds = bInStopWhenAbilityEnds;
	Task->bAllowInterruptAfterBlendOut = bInAllowInterruptAfterBlendOut;
	Task->StartTimeSeconds = InStartTimeSeconds;
	
	return Task;
}

bool UAbilityTask_PlayCombatAnimation::HasSection(const FName SectionName) const
{
	if (IsValid(MontageToPlay))
	{
		const int32 SectionIndex = MontageToPlay->GetSectionIndex(SectionName); 
		return SectionIndex != INDEX_NONE;
	}

	return false;
}

void UAbilityTask_PlayCombatAnimation::MoveToSection(const FName SectionName)
{
	const USkeletalMeshComponent* SkeletalMesh = GetCombatMesh();
	UAnimInstance* AnimInstance = GetCombatAnimInstance();
	Internal_CurrentMontageJumpToSection(SkeletalMesh, AnimInstance, SectionName);
}

void UAbilityTask_PlayCombatAnimation::SetNextSection(const FName CurrentSectionName, const FName NextSectionName)
{
	const USkeletalMeshComponent* SkeletalMesh = GetCombatMesh();
	UAnimInstance* AnimInstance = GetCombatAnimInstance();
	Internal_CurrentMontageSetNextSectionName(SkeletalMesh, AnimInstance, CurrentSectionName, NextSectionName);
}

float UAbilityTask_PlayCombatAnimation::GetPlayRate() const
{
	return Rate;
}

void UAbilityTask_PlayCombatAnimation::SetPlayRate(const float NewRate)
{
	if (Rate != NewRate)
	{
		const USkeletalMeshComponent* SkeletalMesh = GetCombatMesh();
		UAnimInstance* AnimInstance = GetCombatAnimInstance();	
		Internal_CurrentMontageSetPlayRate(SkeletalMesh, AnimInstance, NewRate);
		Rate = NewRate;
	}
}

void UAbilityTask_PlayCombatAnimation::ResetPlayRate() const
{
	UAnimInstance* AnimInstance = GetCombatAnimInstance();
	if (IsValid(MontageToPlay) && IsValid(AnimInstance))
	{
		AnimInstance->Montage_SetPlayRate(MontageToPlay, Rate);
	}
}

USkeletalMeshComponent* UAbilityTask_PlayCombatAnimation::GetCombatMesh_Implementation() const
{
	if (!IsValid(Ability))
	{
		return nullptr;
	}
	
	return UNinjaCombatFunctionLibrary::GetCombatMesh(GetAvatarActor());
}

UAnimInstance* UAbilityTask_PlayCombatAnimation::GetCombatAnimInstance_Implementation() const
{
	if (!IsValid(Ability))
	{
		return nullptr;
	}
	
	return UNinjaCombatFunctionLibrary::GetAnimationInstance(GetAvatarActor());
}

void UAbilityTask_PlayCombatAnimation::PlayAnimation()
{
	if (Ability == nullptr || !AbilitySystemComponent.IsValid())
	{
		ABILITY_LOG(Warning, TEXT("UAbilityTask_PlayMontageAndWait called on invalid Ability/AbilitySystemComponent"));
		return;
	}
	
	const USkeletalMeshComponent* SkeletalMesh = GetCombatMesh();
	if (!IsValid(SkeletalMesh))
	{
		ABILITY_LOG(Warning, TEXT("UAbilityTask_PlayMontageAndWait call with an invalid Skeletal Mesh!"));
		return;
	}
	
	UAnimInstance* AnimInstance = GetCombatAnimInstance();
	if (!IsValid(AnimInstance))
	{
		ABILITY_LOG(Warning, TEXT("UAbilityTask_PlayMontageAndWait call with an invalid Animation Instance!"));
		return;
	}

	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnCombatAnimationReady.Broadcast();
	}
	
	bool bPlayedMontage = false;
	const float MontagePlayResult = Internal_PlayMontage(SkeletalMesh, AnimInstance);
	
	if (MontagePlayResult > 0.f)
	{
		// Playing a montage could potentially fire off a callback into game code which could kill this ability! Early out if we are  pending kill.
		if (ShouldBroadcastAbilityTaskDelegates() == false)
		{
			return;
		}

		InterruptedHandle = Ability->OnGameplayAbilityCancelled.AddUObject(this, &ThisClass::HandleGameplayAbilityCancelled);

		BlendedInDelegate.BindUObject(this, &ThisClass::OnMontageBlendedIn);
		AnimInstance->Montage_SetBlendedInDelegate(BlendedInDelegate, MontageToPlay);
		
		BlendingOutDelegate.BindUObject(this, &UAbilityTask_PlayMontageAndWait::OnMontageBlendingOut);
		AnimInstance->Montage_SetBlendingOutDelegate(BlendingOutDelegate, MontageToPlay);

		MontageEndedDelegate.BindUObject(this, &UAbilityTask_PlayMontageAndWait::OnMontageEnded);
		AnimInstance->Montage_SetEndDelegate(MontageEndedDelegate, MontageToPlay);

		ACharacter* Character = Cast<ACharacter>(GetAvatarActor());
		if (Character && (Character->GetLocalRole() == ROLE_Authority || (Character->GetLocalRole() == ROLE_AutonomousProxy && Ability->GetNetExecutionPolicy() == EGameplayAbilityNetExecutionPolicy::LocalPredicted)))
		{
			Character->SetAnimRootMotionTranslationScale(AnimRootMotionTranslationScale);
		}

		bPlayedMontage = true;
	}

	if (bPlayedMontage)
	{
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCombatAnimationStarted.Broadcast();
		}
	}
	else
	{
		ABILITY_LOG(Warning, TEXT("UAbilityTask_PlayMontageAndWait called in Ability %s failed to play montage %s; Task Instance Name %s."), *Ability->GetName(), *GetNameSafe(MontageToPlay),*InstanceName.ToString());
		if (ShouldBroadcastAbilityTaskDelegates())
		{
			OnCancelled.Broadcast();
		}
	}

	SetWaitingOnAvatar();
}

bool UAbilityTask_PlayCombatAnimation::StopPlayingAnimationUsingCombatAnimInstance()
{
	if (!IsValid(Ability))
	{
		return false;
	}

	const FGameplayAbilityActorInfo* ActorInfo = Ability->GetCurrentActorInfo();
	if (ActorInfo == nullptr)
	{
		return false;
	}

	const USkeletalMeshComponent* SkeletalMesh = GetCombatMesh();
	if (!IsValid(SkeletalMesh))
	{
		return false;
	}	
	
	UAnimInstance* AnimInstance = GetCombatAnimInstance();
	if (!IsValid(AnimInstance))
	{
		return false;
	}
	
	const UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.Get();
	if (!IsValid(AbilityComponent))
	{
		return false;
	}
	
	const UGameplayAbility* AnimatingAbility = nullptr;
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION <= 5
		AnimatingAbility = const_cast<UAbilitySystemComponent*>(AbilityComponent)->GetAnimatingAbility();
#else
		AnimatingAbility = AbilityComponent->GetAnimatingAbility();
#endif
	
	const bool bMontageIsActive = AnimInstance->Montage_IsActive(MontageToPlay);
	if (IsValid(AbilityComponent) && (bAnimationWasCancelled || AnimatingAbility == Ability) && bMontageIsActive)
	{
		// Unbind delegates so they don't get called as well.
		FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(MontageToPlay);
		UnbindDelegatesFromMontageInstance(MontageInstance);
		Internal_CurrentMontageStop(SkeletalMesh, AnimInstance);
		return true;
	}

	return false;
}

void UAbilityTask_PlayCombatAnimation::UnbindDelegatesFromMontageInstance(FAnimMontageInstance* MontageInstance)
{
	if (MontageInstance)
	{
		MontageInstance->OnMontageBlendingOutStarted.Unbind();
		MontageInstance->OnMontageEnded.Unbind();

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 3)
		MontageInstance->OnMontageBlendedInEnded.Unbind();
#endif
	}
}

void UAbilityTask_PlayCombatAnimation::HandleGameplayAbilityCancelled()
{
	bAnimationWasCancelled = true;
	OnGameplayAbilityCancelled();
}

void UAbilityTask_PlayCombatAnimation::HandleOriginalAnimationBlendIn()
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnCombatAnimationBlendIn.Broadcast();
	}
}

void UAbilityTask_PlayCombatAnimation::HandleOriginalAnimationCompleted()
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnCombatAnimationCompleted.Broadcast();
	}
}

void UAbilityTask_PlayCombatAnimation::HandleOriginalAnimationBlendOut()
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnCombatAnimationBlendOut.Broadcast();
	}	
}

void UAbilityTask_PlayCombatAnimation::HandleOriginalAnimationCancelled()
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnCombatAnimationCancelled.Broadcast();
	}	
}

void UAbilityTask_PlayCombatAnimation::HandleOriginalAnimationInterrupted()
{
	if (ShouldBroadcastAbilityTaskDelegates())
	{
		OnCombatAnimationInterrupted.Broadcast();
	}	
}

bool UAbilityTask_PlayCombatAnimation::IsValidNinjaGASAbilityComponent(const UAbilitySystemComponent* AbilityComponent) const
{
	static const TCHAR* CustomAbilitySystemComponentName = TEXT("/Script/NinjaGAS.NinjaGASAbilitySystemComponent");
	static const UClass* CustomAbilitySystemClass = FSoftClassPath(CustomAbilitySystemComponentName).TryLoadClass<UAbilitySystemComponent>();
	return CustomAbilitySystemClass != nullptr && AbilityComponent->IsA(CustomAbilitySystemClass);
}

bool UAbilityTask_PlayCombatAnimation::ShouldRouteToDifferentMesh(const USkeletalMeshComponent* SkeletalMesh, const UAnimInstance* AnimInstance, const UAbilitySystemComponent* AbilityComponent) const
{
	const USkeletalMeshComponent* MeshToPlayMontage = AnimInstance->GetOwningComponent();
	return IsValid(MeshToPlayMontage) && MeshToPlayMontage != SkeletalMesh && IsValidNinjaGASAbilityComponent(AbilityComponent);
}

float UAbilityTask_PlayCombatAnimation::Internal_PlayMontage(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance)
{
	UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.IsValid() ? AbilitySystemComponent.Get() : nullptr;
	if (!IsValid(AbilityComponent) || !IsValid(Ability) || !IsValid(MontageToPlay) || !IsValid(SkeletalMesh) || !IsValid(AnimInstance))
	{
		return 0.f;
	}
	
	if (ShouldRouteToDifferentMesh(SkeletalMesh, AnimInstance, AbilityComponent))
	{
		static const FName PlayMontageForMeshName(TEXT("PlayMontageForMesh"));
		if (UFunction* PlayMontageForMeshFunc = AbilityComponent->FindFunction(PlayMontageForMeshName))
		{
			// Must match the reflected function signature exactly.
			struct FPlayMontageForMesh_Params
			{
				UGameplayAbility* AnimatingAbility;
				USkeletalMeshComponent* InMesh;
				FGameplayAbilityActivationInfo ActivationInfo;
				UAnimMontage* Montage;
				float InPlayRate;
				bool bOverrideBlendIn;
				FMontageBlendSettings BlendInOverride;
				FName StartSectionName;
				float StartTimeSeconds;
				bool bReplicateMontage;
				float ReturnValue;
			};

			FPlayMontageForMesh_Params Params;
			Params.AnimatingAbility = Ability;
			Params.InMesh = AnimInstance->GetOwningComponent();
			Params.ActivationInfo = Ability->GetCurrentActivationInfo();
			Params.Montage = MontageToPlay;
			Params.InPlayRate = Rate;
			Params.bOverrideBlendIn = false;                   
			Params.BlendInOverride = FMontageBlendSettings();
			Params.StartSectionName = StartSection;
			Params.StartTimeSeconds = StartTimeSeconds;
			Params.bReplicateMontage = true;

			AbilityComponent->ProcessEvent(PlayMontageForMeshFunc, &Params);
			return Params.ReturnValue;
		}
	}
	
	return AbilityComponent->PlayMontage(Ability, Ability->GetCurrentActivationInfo(), MontageToPlay, Rate, StartSection, StartTimeSeconds);	
}

void UAbilityTask_PlayCombatAnimation::Internal_CurrentMontageStop(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, const float OverrideBlendOutTime)
{
	UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.IsValid() ? AbilitySystemComponent.Get() : nullptr;
	if (!IsValid(AbilityComponent) || !IsValid(Ability) || !IsValid(MontageToPlay) || !IsValid(SkeletalMesh) || !IsValid(AnimInstance))
	{
		return;
	}

	if (ShouldRouteToDifferentMesh(SkeletalMesh, AnimInstance, AbilityComponent))
	{
		static const FName StopMontageForMeshName(TEXT("CurrentMontageStopForMesh"));
		if (UFunction* StopFunc = AbilityComponent->FindFunction(StopMontageForMeshName))
		{
			struct FCurrentMontageStopForMesh_Params
			{
				USkeletalMeshComponent* InMesh;
				float OverrideBlendOutTime;
			};

			FCurrentMontageStopForMesh_Params Params;
			Params.InMesh = AnimInstance->GetOwningComponent();
			Params.OverrideBlendOutTime = OverrideBlendOutTime;

			AbilityComponent->ProcessEvent(StopFunc, &Params);
			return;
		}
	}

	AbilityComponent->CurrentMontageStop(OverrideBlendOutTime);
}

void UAbilityTask_PlayCombatAnimation::Internal_CurrentMontageJumpToSection(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, const FName SectionName)
{
	UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.IsValid() ? AbilitySystemComponent.Get() : nullptr;
	if (!IsValid(AbilityComponent) || !IsValid(Ability) || !IsValid(MontageToPlay) || !IsValid(SkeletalMesh) || !IsValid(AnimInstance))
	{
		return;
	}

	if (ShouldRouteToDifferentMesh(SkeletalMesh, AnimInstance, AbilityComponent))
	{
		static const FName JumpToSectionForMeshName(TEXT("CurrentMontageJumpToSectionForMesh"));
		if (UFunction* JumpFunc = AbilityComponent->FindFunction(JumpToSectionForMeshName))
		{
			struct FCurrentMontageJumpToSectionForMesh_Params
			{
				USkeletalMeshComponent* InMesh;
				FName SectionName;
			};

			FCurrentMontageJumpToSectionForMesh_Params Params;
			Params.InMesh = AnimInstance->GetOwningComponent();
			Params.SectionName = SectionName;

			AbilityComponent->ProcessEvent(JumpFunc, &Params);
			return;
		}
	}

	AbilityComponent->CurrentMontageJumpToSection(SectionName);
}

void UAbilityTask_PlayCombatAnimation::Internal_CurrentMontageSetNextSectionName(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, const FName CurrentSectionName, const FName NextSectionName)
{
	UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.IsValid() ? AbilitySystemComponent.Get() : nullptr;
	if (!IsValid(AbilityComponent) || !IsValid(Ability) || !IsValid(MontageToPlay) || !IsValid(SkeletalMesh) || !IsValid(AnimInstance))
	{
		return;
	}

	if (ShouldRouteToDifferentMesh(SkeletalMesh, AnimInstance, AbilityComponent))
	{
		static const FName SetNextSectionForMeshName(TEXT("CurrentMontageSetNextSectionNameForMesh"));
		if (UFunction* SetNextFunc = AbilityComponent->FindFunction(SetNextSectionForMeshName))
		{
			struct FCurrentMontageSetNextSectionNameForMesh_Params
			{
				USkeletalMeshComponent* InMesh;
				FName FromSectionName;
				FName ToSectionName;
			};

			FCurrentMontageSetNextSectionNameForMesh_Params Params;
			Params.InMesh = AnimInstance->GetOwningComponent();
			Params.FromSectionName = CurrentSectionName;
			Params.ToSectionName = NextSectionName;

			AbilityComponent->ProcessEvent(SetNextFunc, &Params);
			return;
		}
	}

	AbilityComponent->CurrentMontageSetNextSectionName(CurrentSectionName, NextSectionName);
}

void UAbilityTask_PlayCombatAnimation::Internal_CurrentMontageSetPlayRate(const USkeletalMeshComponent* SkeletalMesh, UAnimInstance* AnimInstance, float PlayRate)
{
	UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.IsValid() ? AbilitySystemComponent.Get() : nullptr;
	if (!IsValid(AbilityComponent) || !IsValid(Ability) || !IsValid(MontageToPlay) || !IsValid(SkeletalMesh) || !IsValid(AnimInstance))
	{
		return;
	}

	if (ShouldRouteToDifferentMesh(SkeletalMesh, AnimInstance, AbilityComponent))
	{
		static const FName SetPlayRateForMeshName(TEXT("CurrentMontageSetPlayRateForMesh"));
		if (UFunction* SetPlayRateFunc = AbilityComponent->FindFunction(SetPlayRateForMeshName))
		{
			struct FCurrentMontageSetPlayRateForMesh_Params
			{
				USkeletalMeshComponent* InMesh;
				float InPlayRate;
			};

			FCurrentMontageSetPlayRateForMesh_Params Params;
			Params.InMesh = AnimInstance->GetOwningComponent();
			Params.InPlayRate = PlayRate;

			AbilityComponent->ProcessEvent(SetPlayRateFunc, &Params);
			return;
		}
	}

	AbilityComponent->CurrentMontageSetPlayRate(PlayRate);
}
