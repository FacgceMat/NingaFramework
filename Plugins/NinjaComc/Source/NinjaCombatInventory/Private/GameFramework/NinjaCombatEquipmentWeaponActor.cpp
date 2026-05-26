// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatEquipmentWeaponActor.h"

#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Types/FCombatEquipmentFunctionLibrary.h"

ANinjaCombatEquipmentWeaponActor::ANinjaCombatEquipmentWeaponActor(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bUseItemLevelAsEffectLevel = true;
	DefaultItemLevel = 1.f;

	const UClass* ReceiverClass = GetEquipmentActorComponentClass();
	if (ReceiverClass)
	{
		static const FName EquipmentReceiverName(TEXT("EquipmentReceiver"));
		EquipmentReceiver = Cast<UActorComponent>(ObjectInitializer.CreateDefaultSubobject(
			this, EquipmentReceiverName, ReceiverClass, ReceiverClass));
	}
}

void ANinjaCombatEquipmentWeaponActor::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	// In case (unlikely) the object initializer path could not be resolved on construction.
	if (!IsValid(EquipmentReceiver))
	{
		const UClass* ReceiverClass = GetEquipmentActorComponentClass();
		if (ReceiverClass)
		{
			static const FName EquipmentReceiverName(TEXT("EquipmentReceiver"));
			EquipmentReceiver = NewObject<UActorComponent>(this, ReceiverClass, EquipmentReceiverName);
			
			if (IsValid(EquipmentReceiver))
			{
				EquipmentReceiver->RegisterComponent();
				EquipmentReceiver->Activate();
			}
		}
	}	
}

float ANinjaCombatEquipmentWeaponActor::GetHitEffectLevel_Implementation() const
{
	return FCombatEquipmentFunctionLibrary::GetAvatarForEquipmentActor(this, DefaultItemLevel);
}

AActor* ANinjaCombatEquipmentWeaponActor::GetWeaponOwner_Implementation() const
{
	return FCombatEquipmentFunctionLibrary::GetAvatarForEquipmentActor(this); 
}
