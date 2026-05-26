// Ninja Bear Studio Inc., all rights reserved.
#include "Factories/Factory_CombatDefenseDefinition.h"

#include "Data/NinjaCombatDefenseDataAsset.h"

UFactory_CombatDefenseDefinition::UFactory_CombatDefenseDefinition(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	SupportedClass = UNinjaCombatDefenseDataAsset::StaticClass();
	bEditAfterNew = true;
	bCreateNew = true;
}

UObject* UFactory_CombatDefenseDefinition::FactoryCreateNew(UClass* Class, UObject* InParent, const FName Name,
	const EObjectFlags Flags, UObject* Context, FFeedbackContext* Warn)
{
	check(Class->IsChildOf(UNinjaCombatDefenseDataAsset::StaticClass()));
	return NewObject<UNinjaCombatDefenseDataAsset>(InParent, Class, Name, Flags | RF_Transactional, Context);
}