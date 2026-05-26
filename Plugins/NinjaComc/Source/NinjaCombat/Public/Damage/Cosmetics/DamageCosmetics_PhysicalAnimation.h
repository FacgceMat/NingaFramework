// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Damage/NinjaCombatDamageCosmetics.h"
#include "DamageCosmetics_PhysicalAnimation.generated.h"

/**
 * Plays a Physical Animation for damage.
 */
UCLASS(DisplayName = "Physical Animation")
class NINJACOMBAT_API UDamageCosmetics_PhysicalAnimation : public UNinjaCombatDamageCosmetics
{
	
	GENERATED_BODY()

public:

	UDamageCosmetics_PhysicalAnimation();
	
	// -- Begin Damage Handler implementation
	virtual void HandleDamage_Implementation(UActorComponent* DamageManager, const FGameplayCueParameters& Parameters) const override;
	// -- End Damage Handler implementation

protected:

	/** If any of these tags are present in the incoming effect, the animation is blocked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Cosmetics")
	FGameplayTagContainer FilteredSourceTags;

	/** If any of these tags are present in the target, the animation is blocked. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Damage Cosmetics")
	FGameplayTagContainer FilteredTargetTags;
	
};
