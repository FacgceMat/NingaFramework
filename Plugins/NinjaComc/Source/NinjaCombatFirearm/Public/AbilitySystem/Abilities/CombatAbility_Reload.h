// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/NinjaCombatFirearmAbility.h"
#include "Components/NinjaCombatFirearmComponent.h"
#include "Types/ECombatReloadTrigger.h"
#include "CombatAbility_Reload.generated.h"

class UCombatEffect_Reloading;
class UAbilityTask_WaitGameplayEvent;

/**
 * Handles reloading, which takes ammo from the avatar's Ammo Storage and adds to a given firearm.
 */
UCLASS()
class NINJACOMBATFIREARM_API UCombatAbility_Reload : public UNinjaCombatFirearmAbility
{
	
	GENERATED_BODY()
	
public:
	
	UCombatAbility_Reload(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	/** 
	 * Provides the amount of ammo for the reload operation.
	 * This is the Ammo Limit defined for the weapon being reloaded.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Reload")
	int32 GetDesiredAmmoForReload() const;
	
	/** 
	 * Provides the total amount of ammo available for reload.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Reload")
	int32 GetAvailableAmmoForReload() const;
	
	/** 
	 * Tries to take ammo from the storage and, if there's any, grants it.
	 * It will use data determined by the ability (ammo clip, stored firearm).
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Abilities|Reload")
	virtual void HandleReloadLoop();

protected:
	
	/** Reload has completed and we are transitioning to the end section. */
	bool bReloadCompleted = false;
	
	/** Determines when ammo is granted to the weapon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Reload")
	ECombatReloadTrigger ReloadPolicy;
	
	/** Gameplay Effect that represents the reloading state. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Firearm")
	TSubclassOf<UCombatEffect_Reloading> ReloadingEffectClass;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void OnAnimationStarted_Implementation() override;
	virtual void HandleEventReceived_Implementation(FGameplayEventData Payload) override;

	/** Provides the ammo storage component from the avatar. */
	UActorComponent* GetAmmoStorage() const;
	
	/** When single reload completes, moves the animation to the final section. */
	void HandleReloadCompleted();
	
private:

	FCombatFirearmReloadPlan ReloadPlan;
	int32 RemainingLoops = 0;
	int32 AmmoGrantedSoFar = 0;
	
	UPROPERTY()
	TObjectPtr<UAbilityTask_WaitGameplayEvent> ReloadEventTask;
	
	FActiveGameplayEffectHandle ReloadingStateHandle;
	
};
