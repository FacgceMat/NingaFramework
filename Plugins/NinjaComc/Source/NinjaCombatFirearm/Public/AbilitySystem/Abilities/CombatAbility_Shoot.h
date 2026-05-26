// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/NinjaCombatFirearmAbility.h"
#include "Types/FCombatFirearmTypes.h"
#include "CombatAbility_Shoot.generated.h"

class UCombatEffect_Shooting;
class UNinjaCombatFirearmComponent;
class UNinjaCombatAim;
class UAbilityTask_FireWeapon;

UENUM(BlueprintType)
enum class EShootAbilityAnimationTrigger : uint8
{
	/** The action starts along with the animation. */
	Started,
	
	/** Waits for the animation to be marked as blended-in. Requires an actual blend. */
	BlendedIn
};

/**
 * Handle shooting, usually from something like a firearm.
 *
 * This ability is designed to support both Projectile and Hit-Scan weapon implementations,
 * running on a repeatable trigger, usually defined by fire-rate.
 *
 * For common one-off projectiles, the basic "Attack" ability is still recommended.
 */
UCLASS()
class NINJACOMBATFIREARM_API UCombatAbility_Shoot : public UNinjaCombatFirearmAbility
{
	
	GENERATED_BODY()

public:

	UCombatAbility_Shoot(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
	
	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr, FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;
	
	void PrepareToFire(bool bFirstShot);
	
	void ExecuteTracerCueLocally(const TArray<FFireRequestResult>& Results) const;

protected:
	
	/** What animation event triggers the shot. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Firearm")
	EShootAbilityAnimationTrigger AnimationTrigger;
	
	/** Gameplay Effect that represents the shooting state and applies the muzzle cue. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Firearm")
	TSubclassOf<UCombatEffect_Shooting> ShootingEffectClass;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	virtual void OnAnimationStarted_Implementation() override;
	virtual void OnAnimationBlendedIn_Implementation() override;
	
	/**
	 * Provides the Fire Weapon Task class based on the ability configuration.
	 * Can be extended if you want to completely change how/which tasks are picked.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Shoot")
	TSubclassOf<UAbilityTask_FireWeapon> GetFireWeaponTaskClass() const;
	
	/** 
	 * Handles events coming from the fire weapon task. 
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Abilities|Shoot")
	void HandleFireWeaponEvent(EFireWeaponResult Event, int32 ShotIndex, bool bSucceeded, const TArray<FFireRequestResult>& Results);
	
	/** 
	 * Initializes the fire weapon task and activates it.
	 */
	virtual void InitializeTaskAndOpenFire();
	
	/** 
	 * Applies gameplay effects to each target from a result.
	 */
	virtual void HandleTargetsFound(int32 ShotIndex, const TArray<FFireRequestResult>& Results);
	
	/** 
	 * Tries to apply the Near Blast information from the entry to the provided context.
	 */
	virtual void ApplyNearBlastDataToContext(FGameplayAbilityTargetData* Entry, FGameplayEffectContextHandle& PerEntryHandle) const;
	
	/** 
	 * Ceases fire, stopping the shoot task and removing the state.
	 */
	void CeaseFire();
	
private:
	
	bool bGeneratedTargetData;
	
	FActiveGameplayEffectHandle ShootingStateHandle;
	
	/** Task that manages the shooting logic. */
	UPROPERTY()
	TObjectPtr<UAbilityTask_FireWeapon> FireWeaponTask = nullptr;
	
};

