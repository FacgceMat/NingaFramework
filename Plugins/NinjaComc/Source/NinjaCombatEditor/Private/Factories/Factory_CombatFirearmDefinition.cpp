// Ninja Bear Studio Inc., all rights reserved.
#include "Factories/Factory_CombatFirearmDefinition.h"

#include "Data/NinjaCombatFirearmDataAsset.h"

UFactory_CombatFirearmDefinition::UFactory_CombatFirearmDefinition(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SupportedClass = UNinjaCombatFirearmDataAsset::StaticClass();
	bEditAfterNew = true;
	bCreateNew = true;
}

UObject* UFactory_CombatFirearmDefinition::FactoryCreateNew(UClass* Class, UObject* InParent, const FName Name,
	const EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	check(Class->IsChildOf(UNinjaCombatFirearmDataAsset::StaticClass()));
	return NewObject<UNinjaCombatFirearmDataAsset>(InParent, Class, Name, Flags | RF_Transactional, Context);
}