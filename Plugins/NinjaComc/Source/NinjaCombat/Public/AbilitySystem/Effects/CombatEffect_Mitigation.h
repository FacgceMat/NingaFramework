// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffect.h"
#include "CombatEffect_Mitigation.generated.h"

/**
 * Generic instant GameplayEffect used to apply mitigation deltas.
 * Modifiers are injected dynamically into the spec at runtime.
 */
UCLASS()
class NINJACOMBAT_API UCombatEffect_Mitigation : public UGameplayEffect
{
	
	GENERATED_BODY()

public:

	/** Maps gameplay effects to their data tags. */
	UPROPERTY(EditDefaultsOnly, Category = "Mitigation")
	TMap<FGameplayAttribute, FGameplayTag> AttributeToDataTagMap;
	
	UCombatEffect_Mitigation();

protected:
	
	void AddModifier(const FGameplayAttribute& Attribute, const FGameplayTag& DataTag);
	
};
