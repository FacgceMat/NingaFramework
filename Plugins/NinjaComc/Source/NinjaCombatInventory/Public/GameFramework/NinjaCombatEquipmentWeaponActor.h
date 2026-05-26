// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/NinjaCombatWeaponActor.h"
#include "NinjaCombatEquipmentWeaponActor.generated.h"

class UActorComponent;

/**
 * A weapon actor that is prepared to be used as Equipment, from the Ninja Inventory.
 */
UCLASS(Abstract, Blueprintable)
class NINJACOMBATINVENTORY_API ANinjaCombatEquipmentWeaponActor : public ANinjaCombatWeaponActor
{
	
	GENERATED_BODY()

public:

	ANinjaCombatEquipmentWeaponActor(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	// -- Begin Actor implementation
	virtual void PostInitializeComponents() override;
	// -- End Actor implementation
	
	// -- Begin Weapon implementation
	virtual float GetHitEffectLevel_Implementation() const override;
	virtual AActor* GetWeaponOwner_Implementation() const override;
	// -- End Weapon implementation
	
protected:

	/** If set to true, uses the Item Level as the Effect Level for damage effects. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Equipment")
	bool bUseItemLevelAsEffectLevel;
	
	/** Level used as default, if the item instance does not provide one. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Equipment")
	bool DefaultItemLevel;
	
private:

	/** The Equipment Receiver, most likely provided by the Inventory System. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess))
	TObjectPtr<UActorComponent> EquipmentReceiver;

	/** Tries to load the UNinjaEquipmentActorComponent */	
	static UClass* GetEquipmentActorComponentClass()
	{
		const FString ClassName = TEXT("/Script/NinjaInventoryEquipment.NinjaEquipmentActorComponent");
		return FSoftClassPath(ClassName).TryLoadClass<UActorComponent>();
	}
};
