// Ninja Bear Studio Inc., all rights reserved.
// ReSharper disable CppUEBlueprintCallableFunctionUnused
#pragma once

#include "CoreMinimal.h"
#include "GameplayCueInterface.h"
#include "NinjaCombatBaseComponent.h"
#include "NinjaCombatDelegates.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"
#include "Interfaces/Components/CombatDefenseManagerInterface.h"
#include "Interfaces/Components/CombatParryManagerInterface.h"
#include "Interfaces/Components/CombatTargetManagerInterface.h"
#include "Types/FDamageList.h"
#include "Types/FDamageResolution.h"
#include "NinjaCombatManagerComponent.generated.h"

class UGameplayEffect;
class UNinjaCombatDamageDataAsset;
class UNinjaCombatDefenseDataAsset;
class UNinjaCombatDamageMitigation;
class UNinjaCombatMeleeScan;

/**
 * Manages targets, damage and defense for a combatant.
 */
UCLASS(Blueprintable, ClassGroup = NinjaCombat, meta = (BlueprintSpawnableComponent))
class NINJACOMBAT_API UNinjaCombatManagerComponent : public UNinjaCombatBaseComponent, public IGameplayCueInterface,
	public ICombatTargetManagerInterface, public ICombatDefenseManagerInterface, public ICombatDamageManagerInterface,
	public ICombatParryManagerInterface
{
	
	GENERATED_BODY()

public:

	/** Broadcasts an attack that has started. */
	UPROPERTY(BlueprintAssignable)
	FAttackStartedMCDelegate OnAttackStarted;

	/** Non-dynamic multicast delegate for the blocking state. */
	FBlockingStateChanged OnBlockingStateChanged;
	
	/** Non-dynamic multicast delegate for the invulnerability state. */
	FInvulnerabilityStateChanged OnInvulnerabilityStateChanged;
	
	/** Non-dynamic multicast delegate for the stagger state. */
	FStaggeredStateChanged OnStaggeredStateChanged;

	/** Non-dynamic multicast delegate for the strafe state. */
	FStrafingStateChanged OnStrafingStateChanged;

	/** Non-dynamic multicast delegate for the parry attacker window. */
	FParryWindowChanged OnParryAttackerWindowChanged;
	
	/** Non-dynamic multicast delegate for the parry victim window. */
	FParryWindowChanged OnParryVictimWindowChanged;

	/** Non-dynamic multicast delegate for the riposte window. */
	FRiposteWindowChanged OnRiposteWindowChanged;
	
	/** Non-dynamic multicast delegate for the owner being knocked down. */
	FKnockedDownStateChanged OnKnockedDownStateChanged;	
	
	/** Non-dynamic multicast delegate for the death flow starting. */
	FOwnerDied OnOwnerStartedDying;

	/** Non-dynamic multicast delegate for the death flow ending. */
	FOwnerDied OnOwnerFinishedDying;

	UNinjaCombatManagerComponent();

	// -- Begin Actor Component implementation
	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Actor Component implementation

	// -- Begin Base Component implementation
	virtual void OnAbilitySystemComponentReceived() override;
	virtual void OnAbilitySystemComponentReset() override;
	// -- End Base Component implementation
	
	// -- Begin Target Manager implementation
	virtual void BindToCombatTargetChangedDelegate_Implementation(const FCombatTargetChangedDelegate& Delegate) override;
	virtual void UnbindFromTargetChangedDelegate_Implementation(const UObject* Source) override;
	virtual AActor* GetCombatTarget_Implementation() const override;
	virtual void SetCombatTarget_Implementation(AActor* NewCombatTarget) override;
	virtual AGameplayAbilityTargetActor* GetAbilityTargetActor_Implementation() const override;
	virtual void SetAbilityTargetActor_Implementation(AGameplayAbilityTargetActor* NewAbilityTargetActor) override;
	virtual void ReceiveTargetingSource_Implementation(AActor* TargetingSource) override;
	virtual void ClearTargetingSource_Implementation(AActor* TargetingSource) override;
	virtual ANinjaCombatMarkerActor* GetTargetLockActor_Implementation() const override;
	// -- End Target Manager implementation

	// -- Begin Defense Manager implementation
	virtual bool IsBlocking_Implementation() const override;
	virtual bool IsInvulnerable_Implementation() const override;
	virtual void MitigateDamage_Implementation(const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) override;
	virtual void BindToBlockingStateChangedDelegate_Implementation(const FBlockingStateChangedDelegate& Delegate) override;
	virtual void BindToInvulnerabilityStateChangedDelegate_Implementation(const FInvulnerabilityStateChangedDelegate& Delegate) override;
	virtual void UnbindFromBlockingStateChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromInvulnerabilityStateChangedDelegate_Implementation(const UObject* Source) override;
	// -- End Defense Manager implementation

	// -- Begin Damage Manager implementation
	virtual const UNinjaCombatDamageDataAsset* GetDamageData_Implementation() const override;
	virtual bool IsStaggered_Implementation() const override;
	virtual bool IsKnockedDown_Implementation() const override;
	virtual bool IsDead_Implementation() const override;
	virtual void CalculateDamage_Implementation(const FDamageCalculationInput& Input, FDamageCalculationOutput& Output) const override;
	virtual void RegisterDamageReceived_Implementation(const FGameplayEffectSpec& EffectSpec) override;
	virtual void HandleDamageReceived_Implementation(const FDamageEntry& DamageEntry) override;
	virtual void EnableRagdollPhysics_Implementation() override;
	virtual void EnterKnockDownState_Implementation() override;
	virtual void EnterDeathState_Implementation() override;
	virtual void StartDying_Implementation() override;
	virtual void FinishDying_Implementation() override;
	virtual void BindToStaggerStateChangedDelegate_Implementation(const FStaggeredStateChangedDelegate& Delegate) override;
	virtual void BindToDamageReceivedDelegate_Implementation(const FDamageReceivedDelegate& Delegate) override;
	virtual void BindToKnockedDownStateChangedDelegate_Implementation(const FKnockedDownStateChangedDelegate& Delegate) override;
	virtual void BindToOwnerDiedDelegate_Implementation(const FOwnerDiedDelegate& Delegate) override;
	virtual void BindToOwnerFinishedDyingDelegate_Implementation(const FOwnerDiedDelegate& Delegate) override;
	virtual void UnbindFromStaggerStateChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromDamageReceivedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromKnockedDownStateChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromOwnerDiedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromOwnerFinishedDyingDelegate_Implementation(const UObject* Source) override;
	// -- End Damage Manager implementation

	// -- Begin Parry Manager implementation
	virtual bool InParryAttackerWindow_Implementation() const override;
	virtual bool InParryVictimWindow_Implementation() const override;
	virtual bool InRiposteWindow_Implementation() const override;
	virtual void BindToParryAttackerWindowChangedDelegate_Implementation(const FParryWindowChangedDelegate& Delegate) override;
	virtual void BindToParryVictimWindowChangedDelegate_Implementation(const FParryWindowChangedDelegate& Delegate) override;
	virtual void BindToRiposteWindowChangedDelegate_Implementation(const FRiposteWindowChangedDelegate& Delegate) override;
	virtual void UnbindFromParryAttackerWindowChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromParryVictimWindowChangedDelegate_Implementation(const UObject* Source) override;
	virtual void UnbindFromRiposteWindowChangedDelegate_Implementation(const UObject* Source) override;
	// -- End Parry Manager implementation
	
	/**
	 * Provides the Combo Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Combo Manager using the Combat Interface on the owner,
	 * if no component is returned, then one will be created, registered and returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheComboManager();

	/**
	 * Provides the Damage Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Damage Manager using the Combat Interface on the owner.
	 * If no component is returned, the Combat Manager - which a valid substitution, is returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheDamageManager();

	/**
	 * Provides the Defense Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Defense Manager using the Combat Interface on the owner.
	 * If no component is returned, the Combat Manager - which a valid substitution, is returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheDefenseManager();

	/**
	 * Provides the Dissolve Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Dissolve Manager using the Combat Interface on the owner,
	 * if no component is returned, then one will be created, registered and returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheDissolveManager();
	
	/**
	 * Provides the Motion Warping component assigned to the owner.
	 *
	 * First, attempts to retrieve the Motion Warping component using the Combat Interface on the owner,
	 * if no component is returned, then one will be created, registered and returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheMotionWarping();

	/**
	 * Provides the Parry Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Parry Manager using the Combat Interface on the owner.
	 * If no component is returned, the Combat Manager - which a valid substitution, is returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheParryManager();
	
	/**
	 * Provides the Target Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Target Manager using the Combat Interface on the owner.
	 * If no component is returned, the Combat Manager - which a valid substitution, is returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheTargetManager();

	/**
	 * Provides the Physical Animation component assigned to the owner.
	 *
	 * First, attempts to retrieve the Physical Animation component using the Combat Interface on the owner,
	 * if no component is returned, then one will be created, registered and returned.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCachePhysicalAnimation();
	
	/**
	 * Provides the Weapon Manager assigned to the owner.
	 *
	 * First, attempts to retrieve the Weapon Warping component using the Combat Interface on the owner,
	 * if no component is returned, then one will be created, registered and returned.
	 *
	 * The default Weapon Manager does not have much value when empty, so it's unlikely that a project
	 * would allow the Combat Manager to create one automatically.
	 *
	 * However, if you are using something like the Inventory System, then you could override the Factory
	 * Function to generate the correct Equipment Weapon Manager by default.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* GetAndCacheWeaponManager();

	/**
	 * Provides the combat reference created/cached by the combat manager.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	USceneComponent* GetForwardReference() const;
	
	/**
	 * Registers a new Melee Scan request and dispatches the proper client and authoritative parts.
	 *
	 * @param MeleeScan		Transfer Object containing the details for the Melee Scan.
	 * @return				An identifier for the Melee Scan Request.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	int32 RegisterMeleeScanRequest(const UNinjaCombatMeleeScan* MeleeScan);

	/**
	 * Cancels an active Melee Scan and dispatches the proper client and authoritative parts.
	 *
	 * @param RequestId
	 *		Melee Scan Request Identifier, provided by "RegisterMeleeScanRequest".
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	void CancelMeleeScanRequest(int32 RequestId);

	/**
	 * Requests a broadcast regarding an attack that is starting.
	 *
	 * @param AbilityTags
	 *		Gameplay Tags that can identify the attack (a Gameplay Ability).
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	void BroadcastAttack(FGameplayTagContainer AbilityTags);

	/**
	 * Receives information about damage that this combat manager has applied.
	 *
	 * @param TargetDamageComponent		Target Damage Manager component that received the damage.
	 * @param DamageEntry				Details about the damage that has been received.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	void ReceiveDamageAppliedToTarget(UActorComponent* TargetDamageComponent, const FDamageEntry& DamageEntry);
	
	/**
	 * Tries to enable the Ragdoll Physics, based on the settings for the owner.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	virtual void TryEnableRagdollPhysics();

	/**
	 * Informs if the owner is currently strafing, from the combat's perspective.
	 *
	 * This may be the case if strafing was deliberately set from an external system, like 
	 * a locomotion system. Or, if the combat's target manager is set to control the strafing
	 * state, then there's an actual target locked.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Combat Manager")
	bool IsStrafing() const;

	/**
	 * Handles The Hit Gameplay Cue defined by the "GameplayCue.Combat.MeleeTrails" Tag.
	 * Routing to this method happens through the Gameplay Cue Interface.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager", DisplayName = "Handle Melee Trails Gameplay Cue")
	void GameplayCue_Combat_MeleeTrails(EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters);
	
	/**
	 * Handles The Hit Gameplay Cue defined by the "GameplayCue.Combat.Hit" Tag.
	 * Routing to this method happens through the Gameplay Cue Interface.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager", DisplayName = "Handle Hit Gameplay Cue")
	void GameplayCue_Combat_Hit(EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters);

	/**
	 * Handles The Hit Gameplay Cue defined by the "GameplayCue.Combat.KnockedOut" Tag.
	 * Routing to this method happens through the Gameplay Cue Interface.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager", DisplayName = "Handle Knocked Out Gameplay Cue")
	void GameplayCue_Combat_KnockedOut(EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters);
	
	/**
	 * Handles The Hit Gameplay Cue defined by the "GameplayCue.Combat.Death" Tag.
	 * Routing to this method happens through the Gameplay Cue Interface.
	 */	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager", DisplayName = "Handle Death Gameplay Cue")
	void GameplayCue_Combat_Death(EGameplayCueEvent::Type EventType, const FGameplayCueParameters& Parameters);
	
protected:

	/** Indicates the owner is in the last stage of the death flow. */
	bool bFinishDyingStarted;
	
	/** Broadcasts a change in the combat target. */
	UPROPERTY(BlueprintAssignable)
	FCombatTargetChangedMCDelegate OnCombatTargetChanged;

	/** Broadcasts a change in the Stagger state. */
	UPROPERTY(BlueprintAssignable)
	FStaggeredStateChangedMCDelegate DynamicStaggerStateChanged;

	/** Broadcasts a change in the Strafing state. */
	UPROPERTY(BlueprintAssignable)
	FStrafingStateChangedMCDelegate DynamicStrafingStateChanged;
	
	/** Broadcasts a change in the Parry Attacker window. */
	UPROPERTY(BlueprintAssignable)
	FParryWindowChangedMCDelegate DynamicParryAttackerWindowChanged;
	
	/** Broadcasts a change in the Parry Victim window. */
	UPROPERTY(BlueprintAssignable)
	FParryWindowChangedMCDelegate DynamicParryVictimWindowChanged;

	/** Broadcasts a change in the Riposte window. */
	UPROPERTY(BlueprintAssignable)
	FRiposteWindowChangedMCDelegate DynamicRiposteWindowChanged;
	
	/**
	 * Broadcasts information about damage applied to the owner.
	 * 
	 * The Struct has a dedicated native breaker that should be transparent for Blueprints but C++ users
	 * can also benefit from it. It's available in as UNinjaCombatFunctionLibrary::BreakDamageStruct. 
	 */
	UPROPERTY(BlueprintAssignable)
	FDamageReceivedMCDelegate DynamicOnDamageReceived;

	/** Broadcasts a player being knocked down, before actually dying. */
	UPROPERTY(BlueprintAssignable)
	FKnockedDownStateChangedMCDelegate DynamicKnockedDownStateChanged;
	
	/** Broadcasts a change in the current Dead State of the owning character. */
	UPROPERTY(BlueprintAssignable)
	FOwnerDiedMCDelegate DynamicOwnerStartedDying;

	/** Broadcasts the end of the death cycle. */
	UPROPERTY(BlueprintAssignable)
	FOwnerDiedMCDelegate DynamicOwnerFinishedDying;
	
	/** Broadcasts information about the blocking state. */
	UPROPERTY(BlueprintAssignable)
	FBlockingStateChangedMCDelegate DynamicBlockingStateChanged;

	/** Broadcasts information about the invulnerability state. */
	UPROPERTY(BlueprintAssignable)
	FInvulnerabilityStateChangedMCDelegate DynamicInvulnerabilityStateChanged;

	/** Gameplay effect for the riposte. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat", NoClear)
	TSubclassOf<UGameplayEffect> RiposteGameplayEffectClass;

	/** Level for the Riposte Effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	float RiposteEffectLevel;
	
	/** If set to true, rotates the Controller to always look at the locked target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager")
	bool bRotateControllerToTarget;

	/** Determines if the pitch should be locked. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager", meta = (EditCondition = "bRotateControllerToTarget"))
	bool bLockControllerPitch;

	/** Determines if the yaw should be locked. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager", meta = (EditCondition = "bRotateControllerToTarget"))
	bool bLockControllerYaw;

	/**
	 * If set to true, overrides the strafing flag, depending on the presence of a target.
	 *
	 * You usually want to have this on for a game where the target-lock is closely related to strafing,
	 * such as a souls-like. But you might want to turn this off for a game that does not have a target
	 * lock, like a survival or adventure shooter.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager")
	bool bTargetingControlsStrafingState;
	
	/** How fast we should interpolate between the current rotation and the look at rotation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager", meta = (EditCondition = "bRotateControllerToTarget"))
	float RotationInterpSpeed;
	
	/**
	 * If set to true, allows locally controlled clients to predict targets, before replication from server.
	 * This will provide an immediate targeting reaction to local player, at the expense of trusting it.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager")
	bool bCanPredictTarget;

	/** The Target Lock actor that will be used in the local player, when locked to a target. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Target Manager")
	TSubclassOf<ANinjaCombatMarkerActor> TargetMarkerActorClass;

	/** All handlers available to this damage manager. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Defense Manager")
	TObjectPtr<UNinjaCombatDefenseDataAsset> DefenseData;
	
	/** All handlers available to this damage manager. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage Manager")
	TObjectPtr<UNinjaCombatDamageDataAsset> DamageData;

	/** 
	 * Determines if the player can enter a knocked down state before dying.
	 * 
	 * When entering a knocked down state, a pre-set ability can be activated via a Gameplay
	 * Event, similar to what happens on death. This Gameplay Ability can apply any relevant
	 * Gameplay Effects, play Montages and so on.
	 * 
	 * The knocked out lasts for the duration of the "KnockedOutDuration" Gameplay Attribute.
	 * If that value is zero, the player will go automatically into the death flow.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Damage Manager")
	bool bCanEnterKnockedDownState;
	
	/**
	 * Determines if the Skeletal Mesh should pause animation processing.
	 * 
	 * This can be useful to keep the character from standing up after finishing a death montage,
	 * especially during Opportunity Attacks, when the victim is "forced" to leave the scene, and
	 * even a looping montage section will be interrupted.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Damage Manager")
	bool bShouldPauseAnimations;
	
	/** Query used by this component, whenever it needs to check for the Death Ability spec. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Combat|Damage Manager")
	FGameplayTagQuery DeathAbilityQuery;
	
	/**
	 * Reacts to a change in any of the tracked Gameplay Tags.
	 */
	virtual void HandleTagChanged(const FGameplayTag CallbackTag, int32 NewCount);

	/**
	 * Sets the strafing value, considering the settings for target lock ownership.
	 *
	 * Not exposed to the public API, since the Combat Manager only sets strafing when the strafing
	 * state tag is detected (the effect is added from an external system) or a target is locked and
	 * this event has ownership over strafing.
	 */
	void SetStrafing(bool bNewStrafing);
	
	/**
	 * Attaches the Target Lock Actor to the current target, creating the new instance if needed.
	 */
	virtual void AttachTargetLockActor();

	/**
	 * Reacts to the current target being destroyed.
	 */
	UFUNCTION()
	virtual void HandleCombatTargetDestroyed(AActor* DestroyedActor);

	/**
	 * Reacts to the current target dying.
	 */	
	UFUNCTION()
	virtual void HandleCombatTargetDeath(AActor* Actor);

	/**
	 * Reacts to the death of a Riposte target.
	 */
	UFUNCTION()
	void HandleRiposteTargetDied(AActor* RiposteTarget);
	
	/**
	 * Detaches the Target Lock Actor from the current target.
	 */
	virtual void DetachTargetLockActor();

	/**
	 * Creates a Target Lock Actor using the Class configured for this component.
	 */
	ANinjaCombatMarkerActor* CreateTargetLockActor() const;

	/**
	 * Executes all damage outcomes assigned to this manager.
	 */
	FDamageOutcomeContext ExecuteDamageOutcomes(const FDamageEntry& DamageEntry);	
	
	/**
	 * Executes all damage cosmetics assigned to this manager.
	 */
	void ExecuteDamageCosmetics(const FGameplayCueParameters& Parameters);

	/**
	 * Notifies the damage instigator about the damage received.
	 */
	virtual void NotifyDamageInstigator(const FDamageEntry& DamageEntry);
	
	/**
	 * Triggers the Gameplay Event notifying the damage.
	 */
	virtual void BroadcastDamageGameplayEvent(const FDamageOutcomeContext& OutcomeContext);

	/**
	 * Calculates the magnitude used in a hit reaction component.
	 * 
	 * To make something linear, that can be properly translated across multiple systems and
	 * progression, by default the amount of damage applied (health / max. health) is used.
	 */
	virtual float CalculateHitReactionMagnitude(const FDamageEntry& DamageEntry) const;

	/**
	 * Plays a Gameplay Cue related to a damage event.
	 */
	virtual void PlayDamageGameplayCue(const FDamageOutcomeContext& OutcomeContext);

	/**
	 * Creates a forward reference that can be used by this component.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	USceneComponent* CreateForwardReference() const;

	/**
	 * Creates the Combo Manager component used by the Combat System.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateComboManagerComponent() const;

	/**
	 * Creates the Damage Manager component used by the Combat System.
	 * By default, the Damage Manager component is a pointer to the Combat Manager.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateDamageManagerComponent() const;

	/**
	 * Creates the Defense Manager component used by the Combat System.
	 * By default, the Defense Manager component is a pointer to the Combat Manager.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateDefenseManagerComponent() const;
	
	/**
	 * Creates the Dissolve Manager component used by the Combat System.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateDissolveManagerComponent() const;
	
	/**
	 * Creates the Motion Warping component used by the Combat System.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateMotionWarpingComponent() const;

	/**
	 * Creates the Parry Manager component used by the Combat System.
	 * By default, the Parry Manager component is a pointer to the Combat Manager.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateParryManagerComponent() const;
	
	/**
	 * Creates the Physical Animation component used by the Combat System.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreatePhysicalAnimationComponent() const;

	/**
	 * Creates the Target Manager component used by the Combat System.
	 * By default, the Target Manager component is a pointer to the Combat Manager.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateTargetManagerComponent() const;
	
	/**
	 * Creates the Weapon Manager component used by the Combat System.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	UActorComponent* CreateWeaponManagerComponent() const;

	/** 
	 * Checks if the Death Ability is currently active, based on the query property.
	 */
	bool IsDeathAbilityActive() const;
	
	/**
	 * Helper function to create a component for this component's owner.
	 */
	virtual UActorComponent* CreateComponent(const TSubclassOf<UActorComponent>& ComponentClass) const;
	
	/**
	 * Checks if this component should rotate to target, which also determines if it should tick.
	 */
	virtual bool ShouldRotateToTarget() const;
	
	/**
	 * Rotates the owner to face its current target.
	 * A proxy to "RotateControllerToTarget", used to prepare the required data.
	 */
	void RotateToTarget(float DeltaTime);
	
	/**
	 * Rotates the Controller assigned to the owner to the current Combat Target.
	 *
	 * @param Controller		Controller to rotate.
	 * @param CurrentTarget		Target to rotate the controller.
	 * @param DeltaTime			Interval to calculate the rotation.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	void RotateControllerToTarget(AController* Controller, const AActor* CurrentTarget, float DeltaTime);

	/**
	 * Extension point to handle damage that has been applied to a target.
	 * This is only executed in the authoritative version.
	 *
	 * @param TargetDamageComponent		Target Damage Manager component that received the damage.
	 * @param DamageEntry				Details about the damage that has been received.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Combat Manager")
	void HandleDamageAppliedToTarget(UActorComponent* TargetDamageComponent, const FDamageEntry& DamageEntry);

	/**
	 * Applies the riposte effect, from parry damage applied.
	 */
	virtual void TryApplyRiposteEffect(UActorComponent* TargetDamageComponent, const FDamageEntry& DamageEntry);
	
	/**
	 * Timer wrapper for the interface call.
	 */
	UFUNCTION()
	void FinishDyingWrapper();

	/** 
	 * Stops any movement on the character side.
	 */
	virtual void StopCharacterMovement();

	/**
	 * Safely destroys the owner by ensuring no active abilities still remain.
	 * Will postpone the destruction to the next tick if needed, until abilities are finished.
	 */
	UFUNCTION()
	virtual void SafelyDestroyOwner();

	/**
	 * Reacts to the replication of a combat target.
	 *
	 * It should ensure that the local version is different, before triggering any broadcasts, since
	 * the Target Management allows prediction of the local target, for reactive inputs.
	 */
	UFUNCTION()
	virtual void OnRep_CombatTarget(AActor* OldCombatTarget);

	/** Reacts to the replication of the "Blocking" property. */
	UFUNCTION()
	virtual void OnRep_IsBlocking(bool bWasBlocking);

	/** Reacts to the replication of the "Invulnerable" property. */
	UFUNCTION()
	virtual void OnRep_IsInvulnerable(bool bWasInvulnerable);
	
	/** Reacts to the replication of the "Staggered" property. */
	UFUNCTION()
	virtual void OnRep_IsStaggered(bool bWasStaggered);

	/** Reacts to the replication of the "Strafing" property. */
	UFUNCTION()
	virtual void OnRep_IsStrafing(bool bWasStrafing);
	
	/** Reacts to the replication of the "Knocked Down" property. */
	UFUNCTION()
	virtual void OnRep_IsKnockedDown(bool bWasKnockedDown);
	
	/** Reacts to the replication of the "Parry Attacker Window" property. */
	UFUNCTION()
	virtual void OnRep_InParryAttackerWindow(bool bWasInParryAttackerWindow);
	
	/** Reacts to the replication of the "Parry Victim Window" property. */
	UFUNCTION()
	virtual void OnRep_InParryVictimWindow(bool bWasInParryVictimWindow);

	/** Reacts to the replication of the "Riposte Window" property. */
	UFUNCTION()
	virtual void OnRep_InRiposteWindow(bool bWasInRiposteWindow);
	
	/** Reacts to the replication of the "Ragdoll" property. */
	UFUNCTION()
	virtual void OnRep_IsRagdoll();

	/** Reacts to the replication of the "Dead" property. */
	UFUNCTION()
	virtual void OnRep_IsDead();

	/**
	 * Triggers an RPC to set a new Combat Target in the authority.
	 * 
	 * @param NewCombatTarget
	 *		New combat target to be set in the authority.
	 */
	UFUNCTION(Server, Reliable, WithValidation)
	void Server_SetCombatTarget(AActor* NewCombatTarget);
	
private:

	/** Delegate Handle for the Blocking Tag event listener. */
	FDelegateHandle BlockingTagHandle;

	/** Delegate Handle for the Invulnerability Tag event listener. */
	FDelegateHandle InvulnerabilityTagHandle;
	
	/** Delegate Handle for the Staggered Tag event listener. */
	FDelegateHandle StaggeredTagHandle;

	/** Delegate Handle for the Strafing Tag event listener. */
	FDelegateHandle StrafingTagHandle;

	/** Delegate Handle for the Riposte Tag event listener. */
	FDelegateHandle RiposteTagHandle;
	
	/** Delegate Handle for the Knocked Out Tag event listener. */
	FDelegateHandle KnockedDownTagHandle;
	
	/** Delegate Handle for the Death Tag event listener. */
	FDelegateHandle DeathTagHandle;

	/** Handle used to set a timer for the actual "Finish Dying". */
	FTimerHandle DeathTimerHandle;
	
	/** Current combat target, replicated across all actors. */
	UPROPERTY(ReplicatedUsing = OnRep_CombatTarget)
	TObjectPtr<AActor> CombatTarget;

	/** Handles available for current riposte targets. */
	UPROPERTY()
	TMap<TObjectPtr<AActor>, FActiveGameplayEffectHandle> RiposteHandles;
	
	/** Informs if the owning actor is blocking. */
	UPROPERTY(ReplicatedUsing = OnRep_IsBlocking)
	bool bIsBlocking;

	/** Informs if the owning actor is invulnerable. */
	UPROPERTY(ReplicatedUsing = OnRep_IsInvulnerable)
	bool bIsInvulnerable;
	
	/** Informs if the owning actor is staggered. */
	UPROPERTY(ReplicatedUsing = OnRep_IsStaggered)
	bool bIsStaggered;

	/** Informs if the owning actor is knocked down. */
	UPROPERTY(ReplicatedUsing = OnRep_IsKnockedDown)
	bool bIsKnockedDown;	
	
	/** Informs if the owning actor is strafing. */
	UPROPERTY(ReplicatedUsing = OnRep_IsStrafing)
	bool bIsStrafing;
	
	/** Informs if the owning actor is in the parry attacker window. */
	UPROPERTY(ReplicatedUsing = OnRep_InParryAttackerWindow)
	bool bInParryAttackerWindow;
	
	/** Informs if the owning actor is in the parry victim window. */
	UPROPERTY(ReplicatedUsing = OnRep_InParryVictimWindow)
	bool bInParryVictimWindow;

	/** Informs if the owning actor is in the riposte window. */
	UPROPERTY(ReplicatedUsing = OnRep_InRiposteWindow)
	bool bInRiposteWindow;
	
	/** Informs if this character is currently in combat ragdoll mode. */
	UPROPERTY(ReplicatedUsing = OnRep_IsRagdoll)
	bool bIsRagdoll;
	
	/** Control flag to ensure we won't set the ragdoll multiple times. */
	bool bFinishedSettingRagdoll;
	
	/** Informs if the owning actor has died. */
	UPROPERTY(ReplicatedUsing = OnRep_IsDead)
	bool bIsDead;

	/** Cache to the Forward Reference used by combat abilities. */
	UPROPERTY()
	TObjectPtr<USceneComponent> CachedForwardReference;

	/** Cached Combo Manager assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedComboManager;

	/** Cached Damage Manager assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedDamageManager;

	/** Cached Defense Manager assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedDefenseManager;

	/** Cached Dissolve Manager assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedDissolveManager;
	
	/** Cached Motion Warping Component assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedMotionWarping;

	/** Cached Parry Manager Component assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedParryManager;
	
	/** Cached Physical Animation component assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedPhysicalAnimation;
	
	/** Cached Target Manager assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedTargetManager;

	/** Cached Target Manager assigned to this component. */
	UPROPERTY()
	TObjectPtr<UActorComponent> CachedWeaponManager;
	
	/** Target Lock actor maintained by this component. */
	UPROPERTY()
	TObjectPtr<ANinjaCombatMarkerActor> TargetLockActor;

	/** All Melee Scans being tracked by this combat manager. */
	UPROPERTY()
	TMap<int32, TObjectPtr<const UNinjaCombatMeleeScan>> MeleeScanMap;

	/** All timer handles for ongoing scans. */
	TMap<int32, FTimerHandle> MeleeScanTimerHandles; 

	/** The ability target actor currently active. */
	TWeakObjectPtr<AGameplayAbilityTargetActor> AbilityTargetActor;
	
	/** List of recent damage received by this component. */
	UPROPERTY(Replicated)
	FDamageList DamageTakenList;
	
#if WITH_EDITOR
public:
	
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
	
#endif
};


