// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "NinjaCombatBaseComponent.generated.h"

class UAbilitySystemComponent;

UCLASS(Abstract, NotBlueprintable)
class NINJACOMBAT_API UNinjaCombatBaseComponent : public UActorComponent
{
	
	GENERATED_BODY()

public:

	UNinjaCombatBaseComponent();

	// -- Begin Actor Component implementation
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Actor Component implementation

	/**
	 * Checks if the owner has network authority.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	bool OwnerHasAuthority() const;

	/**
	 * Checks if the owner is locally controlled.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	bool OwnerIsLocallyControlled() const;

	/**
	 * Checks if the owner is locally controlled by a player.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	bool OwnerIsLocalPlayer() const;
	
	/**
	 * Evaluates if the owner has a certain Gameplay Tag.
	 * The Ability Component must be available.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	bool HasGameplayTag(const FGameplayTag& TagToCheck) const;

	/**
	 * Retrieves the Ability System Component from the owner, via the ASC interface.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	UAbilitySystemComponent* GetAbilitySystemComponentFromOwner() const;
	
	/**
	 * Provides the Ability System Component already stored.
	 * 
	 * Only ever available if the property "bBindToAbilityComponent" is set to true
	 * or an Ability System Component was provided via the appropriate Setter.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	UAbilitySystemComponent* GetCachedAbilitySystemComponent() const;

	/**
	 * Sets an Ability System Component and triggers the binding.
	 * Alternative to the "bBindToAbilityComponent", which could create a timer.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	void SetAbilitySystemComponent(UAbilitySystemComponent* NewAbilitySystemComponent);

	/** 
	 * Performs a random roll between min/max values, using the Combat System's Random Stream. 
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Components|Base Component")
	float Roll(float Min = 0.f, float Max = 1.f) const;	
	
protected:

	/** Determines if this component will bind to the Ability Component in Begin Play. */
	bool bBindToAbilityComponent;

	/**
	 * Timer-friendly function to connect to the Ability Component.
	 */
	UFUNCTION()
	void BindToAbilitySystemComponent();

	/**
	 * Executes tasks using the Ability System Component.
	 */
	virtual void OnAbilitySystemComponentReceived();

	/**
	 * Executes tasks just before clearing the Ability System Component
	 */	
	virtual void OnAbilitySystemComponentReset();
	
private:

	/** Ability System connected to the owner. */
	UPROPERTY()
	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystemComponentPtr;	
	
};
