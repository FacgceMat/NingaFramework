// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "GameplayEffectTypes.h"
#include "MVVMViewModelBase.h"
#include "NinjaCombatViewModel.generated.h"

class UAbilitySystemComponent;

/**
 * Base class for Ninja Combat view models using the Ability System component. 
 */
UCLASS(Abstract, NotBlueprintable)
class NINJACOMBATUI_API UNinjaCombatViewModel : public UMVVMViewModelBase
{
	
	GENERATED_BODY()

public:

	// -- Begin UObject implementation
	virtual void BeginDestroy() override;
	// -- End UObject implementation

	/**
	 * Provides the Combat Actor current bound to this Viewmodel.
	 * It can be used as a binding to check if the actor was set, or changed.
	 */
	UFUNCTION(BlueprintPure, Category = "NBS|Combat|ViewModels|Base ViewModel", FieldNotify)
	AActor* GetCombatActor() const;	

	/**
	 * Provides the Ability System Component assigned to this Viewmodel.
	 */
	UAbilitySystemComponent* GetAbilitySystemComponent() const;

	/**
	 * Initializes the view model, binding to the combat owner. 
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|ViewModels|Base ViewModel")
	void InitializeCombatViewModel(AActor* CombatActor);
	
	/**
	 * Binds to any components, for the new Actor. 
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|ViewModels|Base ViewModel")
	virtual void BindToCombatSystem(AActor* CombatActor);

	/**
	 * Unbinds from any components, for the old Actor. 
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|ViewModels|Base ViewModel")
	virtual void UnbindFromCombatSystem(AActor* CombatActor);
	
	/**
	 * Binds this View Model to an Ability Component, so it will react to changes in meaningful attributes.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|ViewModels|Base ViewModel")
	virtual void BindToAbilitySystem(const AActor* CombatActor);

	/**
	 * Unbinds this View Model from an Ability Component and clears all current Attribute Bindings.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|ViewModels|Base ViewModel")
	virtual void UnbindFromAbilitySystem();

protected:

	/**
	 * Performs the binding of attributes with a valid Ability System component.
	 *
	 * @param AbilitySystemComponent
	 *		Ability System Component to bind. Must be provided.
	 */
	virtual void BindAttributes(UAbilitySystemComponent* AbilitySystemComponent);

	/**
	 * Binds a setter function to a gameplay attribute's change delegate.
	 *
	 * @param AbilitySystemComponent	Ability Component broadcasting changes. Must be provided.
	 * @param Attribute					Gameplay Attribute to track. Must be valid.
	 * @param SetterFunction			Lambda representing the setter function to invoke. Must be provided.
	 */
	void BindAttribute(UAbilitySystemComponent* AbilitySystemComponent, const FGameplayAttribute& Attribute,
		const TFunction<void (float)>& SetterFunction);
	
	/**
	 * Reacts to a change in an attribute. Must be connected to an Ability System Component.
	 * 
	 * In the default flow, this is done via the "BindToAbilitySystem" function, which is something
	 * that can be exposed to Blueprints. This one can't, since FOnAttributeChangeData is not exposed.
	 *
	 * @param AttributeChangeData
	 *		Information about the parameter that has changed, including the new value.
	 */
	virtual void OnAttributeChanged(const FOnAttributeChangeData& AttributeChangeData);	

	/**
	 * Resets any relevant properties to the original values.
	 */
	virtual void Reset();
	
private:

	TWeakObjectPtr<AActor> CombatActorPtr;

	TMap<FGameplayAttribute, FDelegateHandle> AttributeHandles;

	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystemComponentPtr;
	
};
