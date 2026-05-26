// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "UObject/Interface.h"
#include "CombatMitigationAttributeSet.generated.h"

UINTERFACE(MinimalAPI)
class UCombatMitigationAttributeSet : public UInterface
{
	GENERATED_BODY()
};

/**
 * Marks an attribute set as one that contains relevant attributes for damage mitigation.
 */
class NINJACOMBAT_API ICombatMitigationAttributeSet
{
	
	GENERATED_BODY()

public:

	/**
	 * Provides a list of Gameplay Attributes that will be snapshot for damage mitigation.
	 */
	UFUNCTION(BlueprintCallable, BlueprintNativeEvent, Category = "NBS|Combat|Interfaces|Mitigation Attribute Set")
	TArray<FGameplayAttribute> GetAttributesRelevantForDamageMitigation() const;
	
};
