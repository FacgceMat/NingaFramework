// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "Factory_CombatDamageDefinition.generated.h"

UCLASS()
class NINJACOMBATEDITOR_API UFactory_CombatDamageDefinition : public UFactory
{
	
	GENERATED_BODY()
	
public:

	UFactory_CombatDamageDefinition(const FObjectInitializer& ObjectInitializer);
    
	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;	
	
};
