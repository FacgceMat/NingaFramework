// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Interfaces/Components/CombatPhysicalAnimationInterface.h"
#include "PhysicsEngine/PhysicalAnimationComponent.h"
#include "Types/FCombatPhysicalAnimationSettings.h"
#include "NinjaCombatPhysicalAnimationComponent.generated.h"

struct FGameplayEffectContextHandle;
class UNinjaCombatImpactSetupData;

/**
 * Specialized version of the Motion Warping Component, integrated with the Combat System.
 */
UCLASS(Blueprintable, ClassGroup = NinjaCombat, meta = (BlueprintSpawnableComponent))
class NINJACOMBAT_API UNinjaCombatPhysicalAnimationComponent : public UPhysicalAnimationComponent, public ICombatPhysicalAnimationInterface
{
	
	GENERATED_BODY()

public:
	
	UNinjaCombatPhysicalAnimationComponent(const FObjectInitializer& ObjectInitializer);

	// -- Begin Actor Component implementation
	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	// -- End Actor Component implementation

	// -- Begin Physical Animation Interface
	virtual bool GetImpactSettings_Implementation(FCombatPhysicalAnimationSettings& OutSettings) const override;
	virtual bool ShouldReactToImpact_Implementation(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context) const override;
	virtual float GetImpactReactionTimeLeft_Implementation() const override { return ImpactReactionTimeLeft; }
	virtual void SetImpactSettings_Implementation(const FCombatPhysicalAnimationSettings& NewSettings) override; 
	virtual void HandleImpact_Implementation(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context) override;	
	// -- End Physical Animation Interface

protected:

	/** Setting applied to the mesh, while in physics simulation. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Physical Animation")
	TEnumAsByte<ECollisionEnabled::Type> MeshCollisionDuringPhysicsSimulation;
	
	/** General physical settings for this component, when reacting to damage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Physical Animation")
	FCombatPhysicalAnimationSettings Settings;

	/** Determines if this component is running in debug mode or not. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat Physical Animation")
	bool bEnableDebugMode;

	/**
	 * Checks if the mesh can receive physical animations.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Physical Animation")
	virtual bool IsMeshReadyForPhysicalAnimation() const;
	
	/**
	 * Provides the bone name affected by the provided context.
	 *
	 * @param Context	Settings used for bone name resolution.
	 * @param Hit		Information about the Hit.
	 * @return			The Bone Name included in the Effect Context's Hit Result.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Physical Animation")
	static FName GetBoneName(const FCombatPhysicalAnimationSettings& Context, const FHitResult& Hit);

	/**
	 * Provides the impact strength from the causer, or default.
	 *
	 * @param Context			Settings used for strength resolution.
	 * @param EffectCauser		The source for this impact, potentially implementing an interface. 
	 * @return					Impact strength retrieved via interface, or the default value.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Physical Animation")
	static float GetStrength(const FCombatPhysicalAnimationSettings& Context, const AActor* EffectCauser);
	
	/**
	 * Calculates the impulse to be applied from a given hit.
	 *
	 * @param Hit		Information about the Hit.
	 * @param Strength	Strength of the impulse being applied.
	 * @return			Impulse added to a bone from the given hit.			
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Components|Physical Animation")
	static FVector CalculateImpulse(const FHitResult& Hit, float Strength);
	
	/**
	 * Evaluates the current state and resets simulation if needed.
	 *
	 * @param DeltaTime
	 *		Time elapsed since last frame. Provided by the Tick Function, from where
	 *		this function is usually invoked. 
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Components|Physical Animation")
	void HandleSimulationReset(float DeltaTime);

	void DebugPhysicalHitInformation(FName BoneName, float Strength, float BlendWeight, const FVector& Impulse) const;
	
private:

	bool bEnabledMeshPhysics;
	float ImpactReactionTimeLeft;
	TEnumAsByte<ECollisionEnabled::Type> DefaultMeshCollision; 
	
};
