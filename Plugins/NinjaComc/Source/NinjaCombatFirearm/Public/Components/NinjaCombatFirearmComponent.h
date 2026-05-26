// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectTypes.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Engine/StreamableManager.h"
#include "Types/FCombatFirearmAimIntent.h"
#include "Types/FCombatFirearmAmmoRepData.h"
#include "Types/FCombatFirearmRepData.h"
#include "Types/FCombatFirearmTypes.h"
#include "NinjaCombatFirearmComponent.generated.h"

struct FCombatImpactCosmeticsTableRow;
struct FStreamableHandle;

class UAbilitySystemComponent;
class UAnimMontage;
class UGameplayEffect;
class UNinjaCombatFirearmDataAsset;
class UNinjaCombatAim;
class UNinjaCombatAimAssist;
class UNiagaraSystem;
class USoundBase;

UENUM(BlueprintType)
enum class EShootAbilityActivationMode : uint8
{
	/** Ability is activated by tags, so it has to obtain the weapon itself. */
	AbilityTags, 

	/** This component should not activate the ability itself. */
	External,
	
	/** Ability is activated by Gameplay Event, including the firearm in the payload. */
	GameplayEvent
};

USTRUCT()
struct FCombatFirearmReloadPlan
{
	GENERATED_BODY()

	int32 TotalAmmoToGrant = 0;
	int32 TotalLoopsPlanned = 0;
	int32 AmmoPerLoop = 0;
};

/** 
 * Stores a firearm state. Can be added to Ranged Weapons.
 * 
 * This component does not expose the firearm data directly because that data is designed to 
 * support modification during gameplay. Therefore, this component can be extended to retrieve
 * the data from the Data Asset by default, but you can use other sources too.
 * 
 * One example would be to add multipliers (or even full overrides) from the Dynamic Fragment,
 * from Ninja Inventory, allowing weapons to be upgraded or randomly generated from a baseline.
 */
UCLASS(ClassGroup=(NinjaCombat), meta=(BlueprintSpawnableComponent))
class NINJACOMBATFIREARM_API UNinjaCombatFirearmComponent : public UActorComponent
{
	
	DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnReloadCompleted);
	DECLARE_MULTICAST_DELEGATE(FOnFirearmRepDataChanged);
	DECLARE_MULTICAST_DELEGATE(FOnAmmoChanged);
	
	GENERATED_BODY()

public:

	static FName AimName;
	
	UPROPERTY(BlueprintAssignable)
	FOnReloadCompleted OnReloadCompleted;
	
	FOnFirearmRepDataChanged OnFirearmRepDataChanged;
	FOnFirearmRepDataChanged OnAmmoChanged;
	
	UNinjaCombatFirearmComponent(const FObjectInitializer& ObjectInitializer);

	// -- Begin Actor Component implementation
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void PostInitProperties() override;
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Actor Component implementation
	
	/** 
	 * Provides the firearm data asset assigned to this component.
	 * 
	 * Keep in mind that equivalent functions exposed by this component are designed
	 * to be overriden by custom systems, so it's safer to retrieve data from them.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Components|Firearm")
	const UNinjaCombatFirearmDataAsset* GetFirearmData() const;
	
	/** 
	 * Registers the fire intent. A successful attempt will trigger the related Gameplay Ability.
	 * Once firing actually starts, it will be confirmed by the GAS layer.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Components|Firearm")
	void TryOpenFire();
	
	/** 
	 * Clears the fire intent.
	 * Once the intent is cleared, it will be confirmed by the GAS layer.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Components|Firearm")
	void TryCeaseFire();
	
	/**
	 * Confirms that the weapon is firing, after registering a fire intent.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Components|Firearm")
	void ConfirmOpenFire();
	
	/**
	 * Confirms that the weapon is firing, but predictively.
	 * 
	 * This means anything happening on this client will require server confirmation.
	 * Prediction only happens on locally controlled pawns owning this weapon, but 
	 * without network authority.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	void ConfirmOpenFirePredicted();
	
	/** 
	 * Confirms that the weapon is not firing, after clearing a fire intent.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Components|Firearm")
	void ConfirmCeaseFire();
	
	/**
	 * Confirms that the weapon is not predictively firing any longer.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	void ConfirmCeaseFirePredicted();

	/** 
	 * Provides the actor that owns this weapon.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	AActor* GetWeaponOwner() const;
	
	/** 
	 * Checks if the weapon owner actor has network authority.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool WeaponOwnerHasAuthority() const;
	
	/**
	 * Checks if the weapon owner actor is a locally controlled pawn.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool WeaponOwnerIsLocallyControlled() const;
	
	/** 
	 * Checks if the weapon owner is running in predictive mode.
	 * This means being locally controlled, but not having network authority.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool WeaponOwnerIsPredictive() const;
	
	/** 
	 * Informs if the firearm wants to fire.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool WantsToFire() const;
	
	/** 
	 * Informs if the firearm is currently firing (authoritatively).
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool IsFiring() const;
	
	/** 
	 * Based on internal data, checks if the weapon should continue to fire. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool ShouldContinueFiring() const;
	
	/** 
	 * Informs if the firearm is currently firing (predictively).
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool IsPredictivelyFiring() const;
	
	/** 
	 * Provides the current amount of ammo available to this weapon.
	 * By default, this value is only available on authority and local client.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	int32 GetCurrentAmmo() const { return PredictedAmmo; }
	
	const FCombatFirearmRepData& GetReplicatedFireData() const;
	
	/** 
	 * Fire mode determining repetition and at what point the ability automatically ends. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	EShootAbilityFireMode GetFireMode() const;
	
	/** 
	 * Collision channel used by hit-scan from this firearm. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	ECollisionChannel GetHitScanChannel() const;
	
	/** 
	 * The fire rate expressed in projectiles per second. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetFireRate() const;

	/** 
	 * A value in that determines the precision of each shot, in [0, 1] range (1 = perfect precision). 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetBasePrecision() const;

	/** 
	 * The angular spread (in degrees) for pellets fired simultaneously. 
	 */	
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetSpreadAngle() const;
	
	/** 
	 * Spread applied to precision after each shot (lowers its value, reducing precision). 
	 */	
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetSpreadFactor() const;

	/** 
	 * Maximum spread that to avoid infinite degradation. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetMaxSpreadFactor() const;

	/** 
	 * Maximum distance for a projectile in unreal units. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetEffectiveDistance() const;

	/** 
	 * How many pellets are shot. You can use this for something like a shotgun. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	int32 GetPelletsPerShot() const;

	/** 
	 * How many shots are fired per burst, before the ability automatically ends. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	int32 GetBurstSize() const;

	/** 
	 * The penetration strength for each hit. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetPenetrationPower() const;

	/** 
	 * Provides the gameplay tag query that identifies ammo for this firearm.
	 * 
	 * This query is executed on the Ammo Storage component, which can also be an
	 * abstraction for the Inventory Manager or similar system.
	 * 
	 * You can also extend this function to provide dynamic ammo types, potentially
	 * based on some pre-selected ammo setting, such as "normal or explosive rounds".
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	FGameplayTagQuery GetAmmoQuery() const;
	
	/** 
	 * Maximum ammo this weapon can hold (clip size, heat cap, fuel capacity).
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	int32 GetAmmoLimit() const;
	
	/** 
	 * Initial ammo when the weapon is spawned or equipped.
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	int32 GetInitialAmmo() const;	
	
	/** 
	 * The base damage per pellet, before Gameplay Effect modifications.
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetBasePelletDamage() const;
	
	/** 
	 * Gameplay effect applied when the target is hit by projectile/hit-scan. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	TSubclassOf<UGameplayEffect> GetDamageEffectClass() const;
	
	/** 
	 * True if the weapon has a near blast. Useful for impactful hits while near to targets. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	bool HasNearBlast() const;
	
	/** 
	 * Provides the radius for the nar blast, if applicable. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetNearBlastRadius() const;
	
	/** 
	 * Provides the optional directional angle for the near blast. 
	 */
	UFUNCTION(BlueprintPure, BlueprintNativeEvent, Category = "NBS|Combat|Components|Firearm")
	float GetNearBlastAngle() const;
	
	/** 
	 * Provides the fire animation montage for this weapon. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	UAnimMontage* GetFireMontage() const;
	
	/** 
	 * Provides the reload animation montage for this weapon. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	UAnimMontage* GetReloadMontage() const;	
	
	/** 
	 * Calculates the montage play rate, based on the weapon setup. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	float CalculateFireMontagePlayRate(FName SectionName = NAME_None) const;
	
	/** 
	 * Checks if the weapon is allowed to fire, based on its internal state. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	bool CanFire() const;

	/** 
	 * Provides the current precision, considering active modifiers. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	float GetCurrentPrecision() const;

	/** 
	 * Informs how much time left until this weapon can fire again. 
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	float GetFireCooldownRemaining() const;

	/** 
	 * Receives the notification about a shot that was successfully fired.
	 * Most likely invoked by the Ability/Ability Task handling weapon fire.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	void NotifyShotFired();
	
	/** 
	 * Executes a hit cue locally.
	 * 
	 * Meant to be used for the local player, for targets that won't have the hit
	 * gameplay effect applied (which is the original way to apply the cue).
	 */
	void ExecuteHitCueLocally(const FGameplayEffectContextHandle& ContextHandle) const;
	
	/** 
	 * Notifies a hit, playing its gameplay cue.
	 * 
	 * Meant to be used when hits are not applied to a Gameplay Ability actor, so
	 * they need to go through net multicasts/local gameplay cues.
	 */
	UFUNCTION(NetMulticast, Unreliable)
	void Multicast_WorldHitCue(const FGameplayEffectContextHandle& ContextHandle);
	
	/** 
	 * Evaluates if the provided hit should count to penetration or not. 
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	virtual EPenetrationResponse GetPenetrationResponse(const FHitResult& Hit, const float CurrentPenetrationPower, float& Resistance, float& RemainingPenetrationPower) const;
	
	/** 
	 * Tries to activate the Shoot gameplay ability, using Gameplay Tags from this component.
	 * Returns the outcome from the Ability System activation.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	virtual bool TryActivateShootAbility();
	
	/** 
	 * Tries to cancel the Shoot gameplay ability, using Gameplay Tags from this component.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	void TryCancelShootAbility();
	
	/** 
	 * Hook for the ability end, so we can clear any internal state as needed.
	 */
	void NotifyShootAbilityEnded();
	
	/** 
	 * Sets the predicted ammo and broadcasts all necessary events.
	 */
	void SetPredictedAmmo(int32 NewAmmo, bool bIsAuthoritative = false);
	
	/**
	 * Initializes the firearm ammo state from an external authoritative source
	 * (inventory equipment, save data, etc).
	 *
	 * This resets prediction and reconciliation state and becomes the new
	 * authoritative baseline.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	void SetAuthoritativeAmmo(int32 Ammo);
	
	/**
	 * Returns the ammo value that should be persisted externally.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Firearm")
	int32 GetAuthoritativeAmmo() const;
	
	/** 
	 * Evaluates if ammo reconciliation should occur based on the selected strategy.
	 * 
	 * This function will respect the policy defined by this class (AmmoReconciliationStrategy)
	 * and act accordingly. It's not responsible for actually changing the ammo count.
	 */
	void EvaluateAmmoReconciliation();	
	
	/** Tries to mark a reload. Returns false if reload cannot start. */
	bool MarkReloadStarted();

	/** Called by animation notify each loop iteration. */
	void HandleReloadLoopTick();

	/** Cancels reload immediately. */
	void CancelReload();

	/** Returns whether reload is active. */
	bool IsReloading() const { return bIsReloading; }	
	
	/** Builds deterministic reload plan. */
	bool BuildReloadPlan(FCombatFirearmReloadPlan& OutPlan) const;
	
	/** 
	 * Requests cosmetics for a given row name and executes the callback.
	 * It will either execute it right away, or load the assets and then execute.
	 */
	void RequestImpactCosmetics(FName RowName, TFunction<void(const FCombatImpactCosmeticsTableRow&)> Callback);
	
	/** 
	 * Provides the Aim Instance assigned to this firearm component.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	UNinjaCombatAim* GetAim() const;
	
	/** 
	 * Provides the Aim Instance assigned to this firearm component.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Firearm")
	UNinjaCombatAimAssist* GetAimAssist() const;	
	
	/** 
	 * Provides the current aim intent data.
	 */
	const FCombatFirearmAimIntent& GetAimIntent() const
	{
		return AimIntent;
	}
	
	/** 
	 * Evaluates if the provided new intent is different enough and if so, updates it.
	 * It retrieves the Aim Intent from the controller, via the Aim Intent Provider interface.
	 */
	void UpdateAimIntentFromProvider();
	
protected:
	
	/** Firearm data that provides base operation details. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm")
	TObjectPtr<const UNinjaCombatFirearmDataAsset> FirearmData;
	
	/** Selected ammo reconciliation strategy. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm")
	EAmmoReconciliationStrategy AmmoReconciliationStrategy = EAmmoReconciliationStrategy::CeaseFire;

	/** Time window used for OverTime reconciliation (seconds). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm", meta = (ClampMin = "0.1", Units = Seconds))
	float AmmoReconciliationWindow;
	
	/** The aim instance for the weapon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm", Instanced, NoClear)
	TObjectPtr<UNinjaCombatAim> Aim;
	
	/** The optional Aim Assist for the weapon. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Aim", Instanced)
	TObjectPtr<UNinjaCombatAimAssist> AimAssist;
	
	/** Degrees to consider the aim direction change meaningful. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Aim", meta = (Units = Degrees, ClampMin="0.1", ClampMax="45.0"))
	float AimDirectionDegreesThreshold;
	
	/** Cursor displacement to consider the aim change meaningful. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Aim", meta = (Units = Centimeters))
	float CursorDeltaThreshold;	
	
	/** Pre-computed dot threshold, based on the degrees set. */
	float AimDirectionDotThreshold;
	
	/** 
	 * Montage played by the owner, while this weapon fires. 
	 * 
	 * This should be a looped montage that will be played during the entire fire loop. The play
	 * rate will be adjusted by this component so the montage lenght fits between each shot.
	 * 
	 * If you are doing a looped montage, make sure to match the looped section name with the 
	 * Gameplay Ability section name ("shoot", by default).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Animation")
	TObjectPtr<UAnimMontage> FireMontage;
	
	/** 
	 * Montage played by the owner, while this weapon reloads. 
	 * 
	 * This could be a looped montage that will represent multiple bullets or pellets being loaded
	 * into the weapon, which is commonly the case for shotguns and revolvers. 
	 * 
	 * If you are using  that approach, make sure to match the looped section name with the 
	 * Gameplay Ability section name ("reload", by default).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Animation")
	TObjectPtr<UAnimMontage> ReloadMontage;
	
	/** 
	 * Determines how the Shoot Gameplay Ability is activated by this component.
	 * 
	 * Having the component activating the ability via Gameplay Event is the most straightforward
	 * way to execute the GAS integration, since the ability won't have to execute its query to
	 * find this Firearm Component again, as it will be provided in the event payload.
	 * 
	 * Please note this component does not handle deactivation directly. The ability ends itself,
	 * when the firing intent is removed. However, both Activate/Deactivate functions are available
	 * in this component if you need to use them in your own gameplay flows. 
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Abilities")
	EShootAbilityActivationMode AbilityActivationMode;
	
	/** Gameplay Tag used to send a Gameplay Event that activates the Shoot Gameplay Ability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Abilities", meta = (EditCondition = "AbilityActivationMode == EShootAbilityActivationMode::GameplayEvent"))
	FGameplayTag ShootAbilityEventTag;
	
	/** Gameplay Tag used to activate the Shoot Gameplay Ability. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Firearm|Abilities", meta = (EditCondition = "AbilityActivationMode == EShootAbilityActivationMode::AbilityTags"))
	FGameplayTagContainer ShootAbilityTags;
	
	/** Time the weapon was last fired. */
	UPROPERTY(BlueprintReadOnly, Category = "Firearm")
	float LastFireTime;

	/** Current spread factor modifying the weapon's precision. */
	UPROPERTY(BlueprintReadOnly, Category = "Firearm")
	float CurrentSpreadFactor;

	/** Current burst count. */
	UPROPERTY(BlueprintReadOnly, Category = "Firearm")
	int32 BurstCounter;	
	
	/** Aim Intent which is created on the local client and sent to the auth. */
	FCombatFirearmAimIntent AimIntent;
	
	/** Determines if the weapon is currently reloading. */
	bool bIsReloading = false;

	/** Loops left for the reload. */
	int32 RemainingLoops = 0;
	
	/** Full reload plan, based on both authoritative and predicted ammo available. */
	FCombatFirearmReloadPlan CurrentPlan;	
	
	/** 
	 * Resolves the Ability System Component related to this firearm. 
	 * 
	 * It will take into consideration the owner, its instigator and an attachment parent.
	 * From those, it will attempt to obtain the ASC using the proper interface.
	 * 
	 * You can override this if you have a specific way to obtain the ASC from this component.
	 */
	virtual UAbilitySystemComponent* ResolveAbilitySystemComponent() const;

	/** 
	 * Creates the Gameplay Cue parameters used by the muzzle flash cue.
	 * This is used both for the authoritative and predicted versions.
	 */
	virtual FGameplayCueParameters CreateCueParameters(const FGameplayTag& CueTag, const UAbilitySystemComponent* AbilityComponent) const;

	/** Finds the ammo component assigned to the owner. */
	UActorComponent* GetAmmoStorageComponent() const;
	
	/** Preloads all assets from the impact table while this component is running. */
	void PreloadImpactTable();
	
	/** Caches a row in the internal cosmetics table, if not cached yet. */
	void RequestRowLoad(FName RowName);
	
	/** Receives the notification that a row has been loaded and triggers pending callbacks. */
	void OnRowLoadCompleted(FName RowName);

	/** Clear the internal cache of cosmetic entries. */
	void ClearCosmeticsCache();

	/** Initializes ammo based on the current weapon definition. */
	void InitializeAmmo();
	
	/** When the intent is registered, we must activate the gameplay ability. */
	void ManageFiringIntent();	
	
	/** Applies a change in the firing intent. */
	void HandleFiringIntentChanged();
	
	/** 
	 * Consumes ammo for a confirmed shot.
	 * 
	 * This is the single choke point for changing ammo on both server and client:
	 * 
	 * - Server: consumes authoritative ammo and caches it locally.
	 * - Owning client: consumes predicted ammo only.
	 * 
	 * If ammo reaches zero, this function will force the cease-fire intent.
	 */
	virtual void ConsumeAmmoForShot();	
	
	/** 
	 * Applies an authoritative ammo correction to the locally predicted value.
	 * 
	 * This performs overwrites the predicted ammo, using the authoritative value from 
	 * the replicated ammo data and clears any dirty prediction state.
	 * 
	 * This function is intentionally isolated so subclasses may override it to apply
	 * custom behavior such as smoothing, different trust policies, etc.
	 */
	virtual void ReconcileAmmo();	
	
	/** 
	 * Checks if the reconciliation window has elapsed for time-based strategies.
	 * 
	 * This is a utility function used by the OverTime reconciliation strategy to determine
	 * if enough time has passed since the last reconciliation attempt.
	 */
	bool IsAmmoReconciliationWindowElapsed() const;	
	
	/** Grants ammo on authority. */
	virtual void GrantAmmo(int32 Amount);
	
	/** 
	 * Resets the prediction baseline so we properly define when the next one should happen.
	 * Should be triggered when the prediction and authoritative values align.
	 */
	void ResetAmmoPredictionBaseline();
	
	/** 
	 * Tries to retrieve the Aim Intent from the owner's controller.
	 * The controller should implement "AimIntentProviderInterface".
	 */
	bool QueryAimIntent(FCombatFirearmAimIntent& OutAimIntent) const;
	
	/** 
	 * Sets the aim intent data.
	 */
	void SetAimIntent(const FCombatFirearmAimIntent& NewIntent);	
	
	/** 
	 * Evaluates if the incoming intent is meaningful and should trigger an update.
	 * 
	 * This is based in the exposed properties for degrees and distance (for mouse)
	 * and can be fine-tuned using those properties.
	 */
	bool ShouldUpdateAimIntent(const FCombatFirearmAimIntent& NewIntent) const;
	
	/** Recomputes the Aim Dot threshold, so we have this cached for comparisons. */
	void RecomputeAimDotThreshold();
	
	/** Receives the replicated firearm data, so we can trigger/clear Gameplay Cues. */
	UFUNCTION()
	virtual void OnRep_FirearmRepData();
	
	/** Receives the replicated ammo data, so we can perform any local reconciliation. */
	UFUNCTION()
	virtual void OnRep_AmmoRepData();
	
	/** Generic server function to set a fire intent. Invokes the rep-notify. */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SetFireIntent(bool bNewFireIntent);
	
	/** Sets a new fire intent calculated from the client to the server. */
	UFUNCTION(Server, Unreliable)
	void Server_SetAimIntent(const FCombatFirearmAimIntent& NewIntent);	
	
private:
	
	/** Locks the firing intent, to avoid double-setting from server + replication. */
	bool bHandlingFireIntent = false;
	
	/** We need to keep track of all our cosmetic requests. */
	struct FImpactCosmeticLoadState
	{
		bool bLoaded = false;
		TSharedPtr<FStreamableHandle> Handle;
		TArray<TFunction<void(const FCombatImpactCosmeticsTableRow&)>> PendingCallbacks;
	};
	
	/** All loaded cosmetics, mapped by cosmetic table name. */
	TMap<FName, FImpactCosmeticLoadState> LoadStates;
	
	bool bAmmoPredictionInitialized;
	bool bRegisteredFireIntent;
	bool bFireStartedPredicted;
	bool bAppliedGameplayCue;
	
	/** Locally predicted ammo, also used as active ammo on authority. */
	uint16 PredictedAmmo = 0;

	/** Last processed ammo sequence, to avoid redundant reconciliation. */
	uint8 LastAmmoSequenceId = 0;
	
	/** Last time ammo reconciliation occurred (local time). */
	float LastAmmoReconciliationTime = -FLT_MAX;

	/** True if we have outstanding predicted ammo changes. */
	bool bAmmoPredictionDirty = false;	
	
	FStreamableManager StreamableManager;
	
	/** Last aim intent that was registered and cached. */
	FCombatFirearmAimIntent LastSentAimIntent;
	
	UPROPERTY(ReplicatedUsing = OnRep_FirearmRepData)
	FCombatFirearmRepData FirearmRepData;

	UPROPERTY(ReplicatedUsing = OnRep_AmmoRepData)
	FCombatFirearmAmmoRepData AmmoRepData;
	
#if WITH_EDITOR
public:

	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
	
#endif
};
