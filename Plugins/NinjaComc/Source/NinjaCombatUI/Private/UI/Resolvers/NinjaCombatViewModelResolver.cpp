// Ninja Bear Studio Inc., all rights reserved.
#include "UI/Resolvers/NinjaCombatViewModelResolver.h"

#include "Blueprint/UserWidget.h"
#include "GameFramework/Pawn.h"
#include "UI/ViewModel/NinjaCombatViewModel.h"

UObject* UNinjaCombatViewModelResolver::CreateInstance(const UClass* ExpectedType, const UUserWidget* UserWidget, const UMVVMView* View) const
{
	UNinjaCombatViewModel* ViewModel = NewObject<UNinjaCombatViewModel>(GetOuter(), ExpectedType);
	if (IsValid(ViewModel))
	{
		APawn* OwningPawn = UserWidget->GetOwningPlayerPawn();
		ViewModel->InitializeCombatViewModel(OwningPawn);
		return ViewModel;
	}

	return nullptr;
}

#if WITH_EDITOR && (ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION > 3))
bool UNinjaCombatViewModelResolver::DoesSupportViewModelClass(const UClass* Class) const
{
	if (Class->IsChildOf(UNinjaCombatViewModel::StaticClass()))
	{
		return true;
	}
	
	return Super::DoesSupportViewModelClass(Class);
}
#endif