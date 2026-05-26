// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/Tasks/AbilityTask.h"
#include "Types/FCombatFirearmTypes.h"
#include "AbilityTask_FireWeapon.generated.h"

class UNinjaCombatFirearmComponent;
class UNinjaCombatAim;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FWeaponFiredDelegate, EFireWeaponResult, Result, int32, ShotIndex, bool, bSucceeded, const TArray<FFireRequestResult>&, Results);

/**
 * Ability task responsible for executing continuous weapon firing.
 *
 * UAbilityTask_FireWeapon encapsulates the full firing loop for ranged weapons, including timing, 
 * aim resolution, and shot execution. It is designed to be used by a largely stateless gameplay ability, 
 * which only orchestrates task startup and reacts to firing events.
 *
 * This task:
 * - Owns the firing loop and fire-rate timing
 * - Queries the firearm component to determine if firing can continue
 * - Requests aim data from an aim instance
 * - Executes individual shots over time
 * - Broadcasts shot and termination events to the owning ability
 * - Ends automatically when firing is no longer possible
 *
 * Weapon state such as cooldowns, burst counts, spread accumulation, and ammo is owned exclusively by the 
 * firearm component. The task never mutates weapon state directly beyond notifying it when a shot has been fired.
 *
 * Concrete firing behavior (e.g. hit-scan, projectile spawning) is implemented by overriding HandleShot in 
 * derived task classes. The base task provides a valid no-op implementation and can be instantiated directly.
 *
 * Expected usage:
 * - The owning ability resolves the weapon actor, firearm component, and aim instance
 * - The ability starts this task via FireWeapon
 * - The task drives firing until completion
 * - The ability ends or cancels itself in response to task events
 */
UCLASS(Abstract)
class NINJACOMBATFIREARM_API UAbilityTask_FireWeapon : public UAbilityTask
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable)
	FWeaponFiredDelegate OnWeaponFired;

	/**
	 * Starts a weapon firing task that fully manages the firing loop.
	 *
	 * This task is responsible for:
	 * - Querying the firearm component to determine if the weapon can fire
	 * - Requesting aim data from the provided aim instance
	 * - Executing shots at the appropriate fire rate
	 * - Broadcasting shot events back to the owning ability
	 * - Automatically stopping when the weapon can no longer fire
	 *
	 * The owning ability is expected to:
	 * - Resolve the weapon actor and its firearm component
	 * - Create and configure the aim instance
	 * - Bind to the task's fire event delegate
	 * - End or cancel itself when the task signals that firing has ended
	 *
	 * @param TaskClass			Specialized fire task class (e.g. hitscan, projectile).
	 * @param OwningAbility		Gameplay Ability that owns and manages this task.
	 * @param WeaponActor		Actor representing the ranged weapon being fired.
	 * @param FirearmComponent	Firearm component that provides weapon state and logic.
	 * @return					An initialized fire weapon task, ready for activation.
	 */	
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Tasks|Fire Weapon", meta = (HidePin = "OwningAbility", DefaultToSelf = "OwningAbility"))
	static UAbilityTask_FireWeapon* FireWeapon(TSubclassOf<UAbilityTask_FireWeapon> TaskClass, UGameplayAbility* OwningAbility, AActor* WeaponActor, UNinjaCombatFirearmComponent* FirearmComponent);

	virtual void Activate() override;
	virtual void OnDestroy(bool bInOwnerFinished) override;
	
	bool IsPredicted() const { return bIsPredicted; }
	void SetPredicted(const bool bNewValue) { bIsPredicted = bNewValue; }

	bool InDebugMode() const { return bInDebugMode; }
	void SetDebugMode(const bool bNewValue) { bInDebugMode = bNewValue; }
	
protected:

	UPROPERTY()
	TObjectPtr<AActor> Weapon;

	UPROPERTY()
	TObjectPtr<UNinjaCombatFirearmComponent> Firearm;

	UPROPERTY()
	TObjectPtr<UNinjaCombatAim> Aim;

	int32 ShotIndex = 0;
	FTimerHandle FireTimer;

	bool ShouldExecuteShot() const;
	void TryFire();
	void FireOnce();
	
	virtual void TryNotifyOpenFire();
	virtual void TryNotifyPreFire();
	virtual void TryNotifyCeaseFire();
	
	virtual FCollisionQueryParams CreateNearBlastScanParameters() const;

	bool AbilityHasAuthority() const;

	/** 
	 * Collects near-blast targets before pellet resolution. 
	 */
	virtual bool CollectNearBlastTargets(const FAimRequestResult& AimResult, TArray<FFireRequestResult>& OutResults, TSet<TWeakObjectPtr<AActor>>& OutConsumedActors);
	
	/**
	 * Handles the execution of a single shot.
	 *
	 * This method is called once per shot by the fire weapon task, after aim resolution.
	 *
	 * @param InOutResult		
	 *		Current result that will be filled by the function. It provides input values
	 *		such as start location, rotation shot and pellet IDs, and so on.
	 * 
	 * @return					
	 *		True if the shot was executed successfully, false if execution failed.
	 *		Please note that even empty hit results should return true!
	 */	
	virtual bool HandleShot(FFireRequestResult& InOutResult);
	
	template <class T>
	static T* NewFireWeaponTask(UGameplayAbility* OwningAbility, const TSubclassOf<UAbilityTask_FireWeapon>& TaskClass, FName InstanceName = NAME_None)
	{
		check(OwningAbility);
		
		T* MyObj = NewObject<T>(OwningAbility, TaskClass);
		MyObj->InitTask(*OwningAbility, OwningAbility->GetGameplayTaskDefaultPriority());
		DebugRecordAbilityTaskCreatedByAbility(OwningAbility);
		MyObj->InstanceName = InstanceName;
		return MyObj;
	}
	
	void DebugNearBlast(const FVector& Start, const FVector& Forward, float Radius, float AngleDegrees, const TArray<FHitResult>& AllHits, const TSet<TWeakObjectPtr<AActor>>& AcceptedActors) const;	
	
private:

	bool bNotifiedOpenFire = false;
	bool bHasCommittedFirstShot = false;
	bool bIsPredicted = false;
	bool bInDebugMode = false;
	
};
