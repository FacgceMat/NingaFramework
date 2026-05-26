// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayEffectUIData.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "GameplayEffectUIData_CombatStatus.generated.h"

class UTexture2D;

/**
 * A Component that allows you to describe a Status Effect applied from the Combat System.
 * It can be used on widgets using the "Status Effect" Viewmodel.
 */
UCLASS(DisplayName = "Combat Status UI Data", ClassGroup = NinjaCombat)
class NINJACOMBAT_API UGameplayEffectUIData_CombatStatus : public UGameplayEffectUIData
{
	
	GENERATED_BODY()

public:
	
	/** Gameplay Tag that identifies this status effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Data, meta = (Categories = "Combat.State"))
	FGameplayTag StatusTag;
	
	/** An optional text that describes the effect. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Data)
	FText DisplayName;

	/** Icon that represents this status effect when shown in the UI. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = Data)
	TObjectPtr<UTexture2D> Icon;
	
	UGameplayEffectUIData_CombatStatus();
	
};
