// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Tasks/AbilityTask_WaitTargetDataWithActorCallback.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatActorPoolFunctionLibrary.h"
#include "NinjaCombatFunctionLibrary.h"
#include "AbilitySystem/Interfaces/CombatTargetActorModifierInterface.h"
#include "Interfaces/CombatPoolableActorInterface.h"
#include "Interfaces/Components/CombatTargetManagerInterface.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(AbilityTask_WaitTargetDataWithActorCallback)

UAbilityTask_WaitTargetData* UAbilityTask_WaitTargetDataWithActorCallback::WaitTargetDataWithCallback(
	UGameplayAbility* OwningAbility, const TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType,
	const TSubclassOf<AGameplayAbilityTargetActor>& TargetActorClass)
{
	UAbilityTask_WaitTargetDataWithActorCallback* MyObj = NewAbilityTask<UAbilityTask_WaitTargetDataWithActorCallback>(OwningAbility, "TargetDataTask");
	MyObj->TargetClass = TargetActorClass;
	MyObj->TargetActor = nullptr;
	MyObj->ConfirmationType = ConfirmationType;
	return MyObj;
}

UAbilityTask_WaitTargetData* UAbilityTask_WaitTargetDataWithActorCallback::WaitTargetDataWithCallbackUsingActor(
	UGameplayAbility* OwningAbility, const TEnumAsByte<EGameplayTargetingConfirmation::Type> ConfirmationType,
	AGameplayAbilityTargetActor* TargetActor)
{
	UAbilityTask_WaitTargetDataWithActorCallback* MyObj = NewAbilityTask<UAbilityTask_WaitTargetDataWithActorCallback>(OwningAbility, "TargetDataTask");
	MyObj->TargetClass = nullptr;
	MyObj->TargetActor = TargetActor;
	MyObj->ConfirmationType = ConfirmationType;
	return MyObj;
}

void UAbilityTask_WaitTargetDataWithActorCallback::Activate()
{
	if (!IsValid(Ability))
	{
		EndTask();
		return;
	}

	bool bSpawnedNewActor = false;
	
	if (IsValid(TargetClass))
	{
		const AActor* Avatar = GetAvatarActor();
		AActor* PoolableActor = UNinjaCombatActorPoolFunctionLibrary::TryGetActorFromPool(Avatar, TargetClass);
		if (IsValid(PoolableActor) && PoolableActor->IsA<AGameplayAbilityTargetActor>())
		{
			TargetActor = Cast<AGameplayAbilityTargetActor>(PoolableActor);
		}
		else
		{
			AGameplayAbilityTargetActor* NewActor = nullptr;
			if (BeginSpawningActor(Ability, TargetClass, NewActor))
			{
				TargetActor = NewActor;
				bSpawnedNewActor = true;
			}
		}
	}

	if (!IsValid(TargetActor))
	{
		EndTask();
		return;
	}

	TargetActor->SourceActor = GetAvatarActor();
	TargetClass = TargetActor->GetClass();
	
	// Any actor that is not freshly spawned for this task may still have delegate
	// bindings or runtime state from a previous use, so clean it first.
	//
	if (!bSpawnedNewActor)
	{
		PrepareActorForReuse(TargetActor);
	}	
	
	InitializeTargetActor(TargetActor);

	// Keep all flows as parallel as possible:
	//
	// - Fresh actors are finished into the world and the base task will finalize them 
	// - Reused actors already exist, so just restore the desired transform and finalize
	//
	if (bSpawnedNewActor)
	{
		FinishSpawningActor(Ability, TargetActor);
	}
	else
	{
		const FTransform SpawnTransform = GetOwnerTransform();
		TargetActor->SetActorTransform(SpawnTransform);
		FinalizeTargetActor(TargetActor);
	}

	RegisterWithTargetManager();
	RegisterTargetDataCallbacks();
}

void UAbilityTask_WaitTargetDataWithActorCallback::BeginDestroy()
{
	if (IsValid(TargetActor))
	{
		// We'll do this either way. There's no harm in unbinding "this" from the actor,
		// regardless if it's a pooled actor, or a new one about to be destroyed.
		//
		PrepareActorForReuse(TargetActor);
		
		if (TargetActor->Implements<UCombatPoolableActorInterface>())
		{
			ICombatPoolableActorInterface::Execute_Deactivate(TargetActor);
		}
		else
		{
			TargetActor->Destroy();
		}
		
		TargetActor = nullptr;
	}

	UnregisterFromTargetManager();
	Super::BeginDestroy();
}

FTransform UAbilityTask_WaitTargetDataWithActorCallback::GetOwnerTransform() const
{
	const UAbilitySystemComponent* AbilityComponent = AbilitySystemComponent.Get();
	if (IsValid(AbilityComponent))
	{
		// Same as base class.
		return AbilityComponent->GetOwner()->GetTransform();
	}
	
	const AActor* CurrentAvatar = GetAvatarActor();
	if (IsValid(CurrentAvatar))
	{
		// Should be a safe fallback since it's virtually the same as above.
		return GetAvatarActor()->GetTransform();	
	}
	
	return FTransform::Identity;
}

void UAbilityTask_WaitTargetDataWithActorCallback::FinalizeTargetActor(AGameplayAbilityTargetActor* SpawnedActor) const
{
	ModifyActor(SpawnedActor);
	Super::FinalizeTargetActor(SpawnedActor);
}

void UAbilityTask_WaitTargetDataWithActorCallback::ModifyActor(AGameplayAbilityTargetActor* SpawnedActor) const
{
	if (IsValid(SpawnedActor))
	{
		if (IsValid(Ability) && Ability->Implements<UCombatTargetActorModifierInterface>())
		{
			ICombatTargetActorModifierInterface::Execute_ModifyActor(Ability, SpawnedActor);
		}
	}
}

void UAbilityTask_WaitTargetDataWithActorCallback::PrepareActorForReuse(AGameplayAbilityTargetActor* Actor)
{
	if (IsValid(Actor))
	{
		Actor->TargetDataReadyDelegate.RemoveAll(this);
		Actor->CanceledDelegate.RemoveAll(this);
	}
}

void UAbilityTask_WaitTargetDataWithActorCallback::RegisterWithTargetManager() const
{
	if (IsValid(TargetActor))
	{
		UActorComponent* TargetManager = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(GetAvatarActor());
		if (UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetManager))
		{
			ICombatTargetManagerInterface::Execute_SetAbilityTargetActor(TargetManager, TargetActor);
		}	
	}
}

void UAbilityTask_WaitTargetDataWithActorCallback::UnregisterFromTargetManager() const
{
	UActorComponent* TargetManager = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(GetAvatarActor());
	if (UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetManager))
	{
		ICombatTargetManagerInterface::Execute_SetAbilityTargetActor(TargetManager, nullptr);
	}
}