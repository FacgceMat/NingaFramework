// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Factories/Factory.h"
#include "Factory_CombatFirearmDefinition.generated.h"

UCLASS()
class NINJACOMBATEDITOR_API UFactory_CombatFirearmDefinition : public UFactory
{
	
	GENERATED_BODY()
	
public:

	UFactory_CombatFirearmDefinition(const FObjectInitializer& ObjectInitializer);
    
	virtual UObject* FactoryCreateNew(UClass* Class, UObject* InParent, FName Name, EObjectFlags Flags,
		UObject* Context, FFeedbackContext* Warn) override;	
	
};
