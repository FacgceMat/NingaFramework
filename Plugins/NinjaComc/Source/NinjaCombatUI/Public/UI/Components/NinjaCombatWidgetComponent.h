// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "NinjaCombatWidgetComponent.generated.h"

class UMVVMView;

/**
 * A Widget Component that will set the owner to the Combat ViewModels registered to the widget.
 * 
 * There is no additional benefit from this component, over the default Widget Component, if the widget
 * being hosted does not use any combat ViewModels.
 *
 * You would usually use this component on actors that are being targeted by a player, so their view
 * models must be connected to them as combatants and not to the player attributes. In that case, you
 * should also set the ViewModel initialization to "Create Instance", instead of using the Resolver.
 */
UCLASS(Blueprintable, Category = "Combat", meta=(BlueprintSpawnableComponent))
class NINJACOMBATUI_API UNinjaCombatWidgetComponent : public UWidgetComponent
{
	
	GENERATED_BODY()

public:

	UNinjaCombatWidgetComponent();

	// -- Begin Widget Component implementation
	virtual void InitWidget() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	// -- End Widget Component implementation

protected:

	/**
	 * Time to wait before attempting initialization.
	 *
	 * It may take a few frames for the view models to initialize after the widget and the widget
	 * does not provide a delegate for that, so we'll need to try initializing again after a few
	 * frames.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	float TimeBeforeReattemptInitialization;

	/**
	 * Max attempts to initialize the ViewModels, before giving up.
	 *
	 * This should only be necessary if you are not sure about the widgets that will be hosted by
	 * this component, but it is usually recommended that you only use this component with supported
	 * widgets/ViewModels.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combat")
	int32 MaxInitializationAttempts;

	/**
	 * Tries to set the combat host to combat ViewModels in the widget.
	 * No expectation on the widget itself, but it will look for Combat Viewmodel types.
	 */
	UFUNCTION()
	virtual void TrySetCombatHost();
\
	void ClearInitializationTimer();
	void TrySetCombatHostToObject(AActor* CombatHost, const UMVVMView* View);
	virtual void SetCombatHostToObject(AActor* CombatHost, UObject* ViewObject);
	
private:

	int32 InitializationAttempts;
	FTimerHandle InitializationHandle;
	
};
