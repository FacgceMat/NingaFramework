// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatViewModel.h"
#include "ViewModel_RiposteOpportunity.generated.h"

/**
 * Tracks an active opportunity for a Riposte, using the appropriate state effect/tag
 */
UCLASS(BlueprintType, Blueprintable, DisplayName = "Riposte Opportunity ViewModel")
class NINJACOMBATUI_API UViewModel_RiposteOpportunity : public UNinjaCombatViewModel
{
	
	GENERATED_BODY()

public:

	// -- Begin View Model implementation
	virtual void BindToCombatSystem(AActor* Actor) override;
	virtual void UnbindFromCombatSystem(AActor* OldActor) override;
	// -- End View Model implementation

	bool InRiposteWindow() const { return bInRiposteWindow; }
	void SetInRiposteWindow(bool bNewValue);
	
protected:

	/** Indicates if the character has a riposte window open. */
	UPROPERTY(BlueprintReadWrite, FieldNotify, Setter = "SetInRiposteWindow", Getter = "InRiposteWindow", Category = "Riposte Opportunity")
	bool bInRiposteWindow = false;

	UFUNCTION()
	void HandleRiposteWindowChanged(UActorComponent* ParryManager, bool bNewInRiposteWindow);
	
};

