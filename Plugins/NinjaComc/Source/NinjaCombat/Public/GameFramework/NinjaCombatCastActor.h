// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTargetTypes.h"
#include "GameFramework/NinjaCombatPoolableActor.h"
#include "Interfaces/CombatCastInterface.h"
#include "NinjaCombatCastActor.generated.h"

class USphereComponent;

/**
 * Base implementation of a cast.
 */
UCLASS(Abstract)
class NINJACOMBAT_API ANinjaCombatCastActor : public ANinjaCombatPoolableActor, public ICombatCastInterface
{
	
	GENERATED_BODY()

public:

	/** Name used for the Cast Sphere. Use this if you don't want to create the component. */
	static FName CastSphereName;
	
	ANinjaCombatCastActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// -- Begin Actor implementation
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Actor implementation

	// -- Begin Poolable Actor implementation
	virtual void OnActivation_Implementation() override;
	virtual void OnDeactivation_Implementation() override;
	// -- End Poolable Actor implementation
	
	// -- Begin Combat Cast implementation
	virtual AActor* GetCastOwner_Implementation() const override;
	virtual void SetCastOwner_Implementation(AActor* CastOwner) override;
	virtual void SetGameplayEffectHandle_Implementation(FGameplayEffectSpecHandle& Handle) override;
	virtual void StartCast_Implementation() override;
	// -- End Combat Cast implementation

	/** 
	 * Provides the Cast Sphere assigned to this actor.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Cast Actor")
	USphereComponent* GetCastSphere() const;
	
	/**
	 * If true, managed the removal of the gameplay effect applied.
	 * The removal happens when the actor stops colliding with the cast actor.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Cast Actor")
	bool ShouldManageEffectRemoval() const;
	
	/**
	 * Retrieves a Weapon Actor from the cast source.
	 * Useful if you need to align the Cast Actor with a weapon, or a socket.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Cast Actor")
	AActor* GetWeapon(const FGameplayTagQuery& WeaponQuery) const;
	
	/**
	 * Tries to align the cast actor with the floor.
	 * You can also modify the alignment trace by overwriting "AlignWithFloor".
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Cast Actor")
	void TryAlignWithFloor();

protected:

	/** Handle to the Gameplay Effect Spec applied to the owner. */
	FGameplayEffectSpecHandle GameplayEffectHandle;

	/** If set to true, ignores the source whenever a collision is detected. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast")
	bool bShouldIgnoreSource;

	/**
	 * If set to true, applies and removes the effect while actors are colliding.
	 * This also requires a Gameplay Effect with a duration policity set to "Infinite".
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast")
	bool bManageEffectRemoval;
	
	/**
	 * If set to true, reinforces hit result on targets.
	 * 
	 * Usually, you only need this if your cast should trigger hit/death reactions. Otherwise,
	 * if it's just an area of effect, that applies an effect, you can turn this off.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast")
	bool bReinforceHitResults;

	/** If set to reinforce hit results on each overlap, this is the channel used to collect them. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast", meta = (EditCondition = "bReinforceHitResults"))
	TEnumAsByte<ECollisionChannel> HitResultChannel;
	
	/** If set to true, automatically tries to align the actor with the floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast")
	bool bTryToAlignWithFloor;

	/** Distance (up and down) for the hit-scan that checks for the ground. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast")
	float FloorHeightDistanceCheck;
	
	/** Trace Channel used to detect the floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast", meta = (EditCondition = "bTryToAlignWithFloor"))
	TEnumAsByte<ECollisionChannel> FloorTraceChannel;

	/** An offset added to the final position before placing on the floor. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cast", meta = (EditCondition = "bTryToAlignWithFloor"))
	FVector FloorOffset;

	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Cast Actor")
	void AlignWithFloor();
	
	/**
	 * Applies the Gameplay Effect to the target.
	 *
	 * Must be called in the authoritative version. It's safe to call this function if
	 * there's no Gameplay Effect Handle for targets.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Cast Actor")
	void ApplyEffectToTarget(AActor* Target);

	/**
	 * Removes the Gameplay Effect from the target.
	 *
	 * This is only used if the cast actor is set to manage the removal and the gameplay
	 * effect set to it has an "infinite" duration policy.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Cast Actor")
	bool RemoveEffectFromTarget(AActor* Actor);

	/**
	 * Removes all effects from this cast actor, from any pending target.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Cast Actor")
	void RemoveAllEffects();
	
	/**
	 * Applies the Gameplay Effect to a hit result.
	 *
	 * Must be called in the authoritative version. It's safe to call this function if
	 * there's no Gameplay Effect Handle for targets.
	 */	
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "NBS|Combat|Cast Actor")
	void ApplyEffectToHitResult(const FHitResult& Hit);

	/**
	 * Applies the Data to a Target Ability System Component.
	 *
	 * @param TargetData
	 *		Target Data for targets and the new Effect Context.
	 */
	virtual TArray<FActiveGameplayEffectHandle> ApplyGameplayEffectToData(const FGameplayAbilityTargetDataHandle& TargetData); 

	/**
	 * Allows the caller to set any Dynamic Gameplay Tags to the outgoing effect.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Cast Actor")
	FGameplayTagContainer GetDynamicGameplayTags() const;
	
	/**
	 * Allows the caller to set any additional magnitudes, based on any applicable rule.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Cast Actor")
	TMap<FGameplayTag, float> GetAdditionalSetByCallerMagnitudes() const;
	
	/**
	 * Tries to apply this cast actor's Gameplay Effect to a target.
	 *
	 * It will check if the target should actually receive the effect, based on the
	 * conditions defined by "ShouldApplyToTarget" and then perform a line scan.
	 */
	virtual void TryApplyToTarget(AActor* OtherActor);

	/**
	 * Performs a line trace between this cast actor and the target actor.
	 *
	 * The trace is only meant to hit the other actor, so we can have a proper hit scan
	 * information for the Gameplay Effect context being applied to a target.
	 */
	virtual bool GetHitResultForTarget(FHitResult& OutHitResult, AActor* OtherActor) const;
	
	/**
	 * Checks if a captured target should receive the effect.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Cast Actor")
	bool ShouldApplyToTarget(const AActor* Target);
	
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Cast Actor")
	void HandleOverlapBegin(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Cast Actor")
	void HandleOverlapEnd(UPrimitiveComponent* PrimitiveComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Clears runtime state so this actor is safe for pool reuse. */
	virtual void ResetCastState();

private:

	struct FAppliedEffects
	{
		TArray<FActiveGameplayEffectHandle> Handles;
	};
	
	/** Source, usually an ability, that originated this cast. */
	UPROPERTY(Replicated)
	TWeakObjectPtr<AActor> CastOwnerPtr;

	/** Collision sphere for the cast. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess))
	TObjectPtr<USphereComponent> CastSphere;

	/** All Gameplay Effects applied to a target. They must be removed. */
	TMap<TWeakObjectPtr<AActor>, FAppliedEffects> AppliedEffectsMap;
	
};