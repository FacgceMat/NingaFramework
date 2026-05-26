// Ninja Bear Studio Inc., all rights reserved.
#include "UI/Components/NinjaCombatWidgetComponent.h"

#include "MVVMSubsystem.h"
#include "TimerManager.h"
#include "Interfaces/CombatSystemInterface.h"
#include "Runtime/Launch/Resources/Version.h"
#include "UI/ViewModel/NinjaCombatViewModel.h"
#include "View/MVVMView.h"

UNinjaCombatWidgetComponent::UNinjaCombatWidgetComponent()
{
	TimeBeforeReattemptInitialization = 0.2f;
	MaxInitializationAttempts = 5;
	InitializationAttempts = 0;	
}

void UNinjaCombatWidgetComponent::InitWidget()
{
	Super::InitWidget();

	InitializationAttempts = 0;
	ClearInitializationTimer();
	TrySetCombatHost();
}

void UNinjaCombatWidgetComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearInitializationTimer();
	Super::EndPlay(EndPlayReason);
}

void UNinjaCombatWidgetComponent::TrySetCombatHost()
{
	const UUserWidget* MyWidget = GetWidget();
	AActor* CombatHost = GetOwner();

	if (!IsValid(MyWidget) || !IsValid(CombatHost) || !CombatHost->Implements<UCombatSystemInterface>())
	{
		return;
	}

	const UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	FTimerManager& TimerManager = World->GetTimerManager();
	const UMVVMView* View = UMVVMSubsystem::GetViewFromUserWidget(MyWidget);

	const bool bCanInitializeSources = IsValid(View) && View->AreSourcesInitialized();
	if (bCanInitializeSources)
	{
		TimerManager.ClearTimer(InitializationHandle);
		InitializationAttempts = 0;
		TrySetCombatHostToObject(CombatHost, View);
		return;
	}

	++InitializationAttempts;
	if (InitializationAttempts >= MaxInitializationAttempts)
	{
		ClearInitializationTimer();
		return;
	}

	if (!TimerManager.IsTimerActive(InitializationHandle))
	{
		TimerManager.SetTimer(InitializationHandle, this, &ThisClass::TrySetCombatHost, 
			TimeBeforeReattemptInitialization, true, TimeBeforeReattemptInitialization);
	}
}

void UNinjaCombatWidgetComponent::TrySetCombatHostToObject(AActor* CombatHost, const UMVVMView* View)
{
#if ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION == 3

	const TArrayView<const FMVVMViewSource> Sources = View->GetSources();
	for (const FMVVMViewSource& ViewSource : Sources)
	{
		SetCombatHostToObject(CombatHost, ViewSource.Source);
	}

#elif ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 3)

	const TArrayView<const FMVVMView_Source> Sources = View->GetSources();
	for (const FMVVMView_Source& ViewSource : Sources)
	{
		SetCombatHostToObject(CombatHost, ViewSource.Source);
	}
#endif
}

void UNinjaCombatWidgetComponent::SetCombatHostToObject(AActor* CombatHost, UObject* ViewObject)
{
	UNinjaCombatViewModel* Source = Cast<UNinjaCombatViewModel>(ViewObject);
	if (IsValid(Source))
	{
		Source->InitializeCombatViewModel(CombatHost);
	}
}

void UNinjaCombatWidgetComponent::ClearInitializationTimer()
{
	const UWorld* World = GetWorld();
	if (IsValid(World))
	{
		World->GetTimerManager().ClearTimer(InitializationHandle);
	}
}