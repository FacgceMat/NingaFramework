// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "NinjaCombatFirearmFunctionLibrary.generated.h"

class UNinjaCombatFirearmComponent;

UCLASS()
class NINJACOMBATFIREARM_API UNinjaCombatFirearmFunctionLibrary : public UBlueprintFunctionLibrary
{
	
	GENERATED_BODY()
	
public:
	
	/** 
	 * Gets the firearm component from a given weapon actor.
	 * 
	 * @param WeaponActor		Weapon Actor with a Firearm component
	 * @return					The firearm component assigned to the weapon.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Firearm")
	static UNinjaCombatFirearmComponent* GetFirearmComponent(const AActor* WeaponActor);	
	
	/** 
	 * Finds a firearm component for a weapon represented by the provided query.
	 * 
	 * @param Owner				Actor that may provide a Weapon Manager component.
	 * @param FirearmQuery		Query used to retrieve the firearm with a component.
	 * @return					The firearm component assigned to the weapon.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Firearm")
	static UNinjaCombatFirearmComponent* FindFirearmComponent(const AActor* Owner, const FGameplayTagQuery& FirearmQuery);
	
	/** 
	 * Provides the owner of a firearm component (actor who owns a weapon).
	 * Uses the Combat Weapon Interface on the component's owning actor.
	 * 
	 * @param FirearmComponent	Firearm assigned to a weapon actor or combatant.
	 * @return					The actor who ultimately owns this firearm.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Firearm")
	static AActor* GetFirearmOwner(const UNinjaCombatFirearmComponent* FirearmComponent);
	
	/** 
	 * Tries to set the initial ammo to an owner of the firearm component.
	 * 
	 * @param Owner				Actor that owns a firearm component.
	 * @param InitialAmmo		Ammo to set to the firearm component.
	 * @return					True if the ammo was sent to the component, false otherwise.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Firearm")
	static bool TryOverrideInitialAmmo(const AActor* Owner, int32 InitialAmmo);
	
	/** 
	 * Tries to get the amount of authoritative ammo from a component.
	 * 
	 * @param Owner				Actor that owns a firearm component.
	 * @return					Amount of ammo in the authority.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Firearm")
	static int32 TryGetAuthoritativeAmmo(const AActor* Owner);

	/** 
	 * Provides the Ammo Storage component for a given owner. 
	 * 
	 * @param Owner				Actor that owns the ammo storage.
	 * @return					The actor component implemenenting ICombatAmmoStorageInterface.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Firearm")
	static UActorComponent* GetAmmoStorageComponent(const AActor* Owner);
	
	/**
	 * Checks if a component is a valid Ammo Storage implementation.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|Firearm")
	static bool IsValidAmmoStorageComponent(const UActorComponent* ActorComponent);	
	
};
