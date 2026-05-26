// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Engine/DataAsset.h"
#include "NinjaCombatDefenseDataAsset.generated.h"

class UNinjaCombatDamageMitigation;

/**
 * Configures the damage mitigation pipeline.
 * 
 * These assets can be created for groups of characters or individual characters,
 * with specific requirements. Once configured, they are added to the Combat Manager.
 */
UCLASS()
class NINJACOMBAT_API UNinjaCombatDefenseDataAsset : public UDataAsset
{
	
	GENERATED_BODY()
	
public:
	
	/** Mitigation pipeline executed against incoming damage. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat|Defense Manager")
	TArray<TObjectPtr<UNinjaCombatDamageMitigation>> MitigationPipeline;
	
	UNinjaCombatDefenseDataAsset();
	
private:
	
	template<typename T>
	T* AddDefaultMitigation()
	{
		static_assert(TIsDerivedFrom<T, UNinjaCombatDamageMitigation>::IsDerived, "T must derive from UNinjaCombatDamageMitigation");
		
		const FName InstanceName = MakeUniqueObjectName(this, T::StaticClass());
		T* Instance = NewObject<T>(this, T::StaticClass(), InstanceName);
		MitigationPipeline.Add(Instance);
		return Instance;
	}
	
#if WITH_EDITOR
public:
	
	virtual EDataValidationResult IsDataValid(FDataValidationContext& Context) const override;
	
#endif	
};
