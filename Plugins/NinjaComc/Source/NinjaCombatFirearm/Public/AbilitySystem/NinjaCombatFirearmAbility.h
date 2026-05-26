// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AbilitySystem/NinjaCombatAnimationAbility.h"
#include "NinjaCombatFirearmAbility.generated.h"

class AActor;
class UNinjaCombatFirearmComponent;

/**
 * Base class for firearm-related gameplay abilities. 
 */
UCLASS(Abstract)
class NINJACOMBATFIREARM_API UNinjaCombatFirearmAbility : public UNinjaCombatAnimationAbility
{
	
	GENERATED_BODY()
	
public:
	
	UNinjaCombatFirearmAbility(const FObjectInitializer& ObjectInitializer);
	
	/** 
	 * Provides the ranged weapon currently running this ability.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Firearm")
	AActor* GetRangedWeapon() const;
	
	/** 
	 * Provides the firearm component related to the weapon.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Abilities|Firearm")
	UNinjaCombatFirearmComponent* GetFirearmComponent() const;

protected:
	
	/** Source for the activation. An owner or weapon. */
	UPROPERTY()
	TObjectPtr<AActor> RangedWeapon;
	
	/** The firearm component provided by the weapon. */
	UPROPERTY()
	TObjectPtr<UNinjaCombatFirearmComponent> FirearmComponent; 	
	
	/** Query used to retrieve the firearm related to the ability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Ability|Firearm")
	FGameplayTagQuery WeaponQuery;
	
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
	
	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo, 
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;
	
	/**
	 * Finds the ranged weapon using the provided query and caches it for the activation.
	 * For a valid weapon it will also attempt to retrieve the expected firearm component.
	 */
	void FindAndCacheRangedWeapon(const FGameplayEventData* TriggerEventData);	
	
	/** 
	 * Helps with the creation of a spec, using the internal avatar, firearm and weapon.
	 */
	bool CreateSpecHandle(const TSubclassOf<UGameplayEffect>& EffectClass, FGameplayEffectSpecHandle& OutEffectSpecHandle) const;
	
};
