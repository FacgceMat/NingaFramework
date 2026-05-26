// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatViewModel.h"
#include "ViewModel_KnockedDownState.generated.h"

/**
 * Exposes information about the current knock down state.
 */
UCLASS(BlueprintType, Blueprintable, DisplayName = "Knocked Down State ViewModel")
class NINJACOMBATUI_API UViewModel_KnockedDownState : public UNinjaCombatViewModel
{
	
	GENERATED_BODY()
	
public:
	
	bool IsKnockedDown() const { return bIsKnockedDown; }
	void SetIsKnockedDown(bool bNewValue);
	
	float GetDuration() const { return Duration; }
	void SetDuration(float NewValue);
	
protected:

	/** Indicates if the character is in the knocked down state. */
	UPROPERTY(BlueprintReadWrite, Category = "Knocked Down State", FieldNotify, Getter = "IsKnockedDown", Setter = "SetIsKnockedDown")
	bool bIsKnockedDown = false;
	
	/** Indicates the duration of the knocked down state. */
	UPROPERTY(BlueprintReadWrite, Category = "Knocked Down State", FieldNotify, Getter, Setter)
	float Duration = 0.f;
	
	// -- Begin View Model implementation
	virtual void BindAttributes(UAbilitySystemComponent* AbilitySystemComponent) override;
	virtual void OnAttributeChanged(const FOnAttributeChangeData& AttributeChangeData) override;
	virtual void BindToCombatSystem(AActor* CombatActor) override;
	virtual void UnbindFromCombatSystem(AActor* OldActor) override;
	virtual void Reset() override;
	// -- End View Model implementation
	
	UFUNCTION()
	void HandleKnockedDownStateChanged(UActorComponent* DamageManager, bool bNewValue);
	
};
