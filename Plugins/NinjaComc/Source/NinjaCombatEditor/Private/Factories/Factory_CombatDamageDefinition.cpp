// Ninja Bear Studio Inc., all rights reserved.
#include "Factories/Factory_CombatDamageDefinition.h"

#include "Data/NinjaCombatDamageDataAsset.h"

UFactory_CombatDamageDefinition::UFactory_CombatDamageDefinition(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SupportedClass = UNinjaCombatDamageDataAsset::StaticClass();
	bEditAfterNew = true;
	bCreateNew = true;
}

UObject* UFactory_CombatDamageDefinition::FactoryCreateNew(UClass* Class, UObject* InParent, const FName Name,
	const EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	check(Class->IsChildOf(UNinjaCombatDamageDataAsset::StaticClass()));
	return NewObject<UNinjaCombatDamageDataAsset>(InParent, Class, Name, Flags | RF_Transactional, Context);
}