// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "Types/FCombatPhysicalAnimationSettings.h"
#include "UObject/Interface.h"
#include "CombatPhysicalAnimationInterface.generated.h"

class UNinjaCombatImpactSetupData;

UINTERFACE(MinimalAPI)
class UCombatPhysicalAnimationInterface : public UInterface
{
	GENERATED_BODY()
};

/**
 * Defines the API for a component that executes physical animations.
 */
class NINJACOMBAT_API ICombatPhysicalAnimationInterface
{
	
	GENERATED_BODY()

public:

	/**
	 * Informs if this component is reacting to damage. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Physical Animation")
	bool IsReactingToImpact() const;
	virtual bool IsReactingToImpact_Implementation() const;

	/**
	 * Determines if a reaction should happen for the incoming damage details.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Physical Animation")
	bool ShouldReactToImpact(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context) const;
	virtual bool ShouldReactToImpact_Implementation(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context) const;	
	
	/**
	 * Informs how much time left for an ongoing reaction. 
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Physical Animation")
	float GetImpactReactionTimeLeft() const;

	/**
	 * Provides settings that should be used for the current context.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Physical Animation")
	bool GetImpactSettings(FCombatPhysicalAnimationSettings& OutSettings) const;
	
	/**
	 * Provides a setup that will override the current settings.
	 * 
	 * @param NewSettings
	 *		New Physical Animation Settings used by the component.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Physical Animation")
	void SetImpactSettings(const FCombatPhysicalAnimationSettings& NewSettings);
	
	/**
	 * Evaluates a given Effect Context and plays Physical Animations.
	 *
	 * @param EffectCauser	Actor that generated this impact.
	 * @param Context		Effect Context that generated this impact.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Physical Animation")
	void HandleImpact(const AActor* EffectCauser, const FGameplayEffectContextHandle& Context);
	
};
