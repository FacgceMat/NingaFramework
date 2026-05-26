// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/NinjaCombatViewModel.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "TimerManager.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "Engine/World.h"

void UNinjaCombatViewModel::BeginDestroy()
{
	InitializeCombatViewModel(nullptr);
	Super::BeginDestroy();
}

AActor* UNinjaCombatViewModel::GetCombatActor() const
{
	if (CombatActorPtr.IsValid() && CombatActorPtr->IsValidLowLevelFast())
	{
		return CombatActorPtr.Get();
	}

	return nullptr;
}

void UNinjaCombatViewModel::InitializeCombatViewModel(AActor* CombatActor)
{
	bool bChangedActor = false;
	
	AActor* OldActor = GetCombatActor();
	if (IsValid(OldActor) && OldActor != CombatActor)
	{
		UnbindFromAbilitySystem();
		UnbindFromCombatSystem(OldActor);
		Reset();
		bChangedActor = true;
	}

	if (IsValid(CombatActor))
	{
		CombatActorPtr = CombatActor;
		BindToAbilitySystem(CombatActor);
		BindToCombatSystem(CombatActor);
		bChangedActor = true;
	}

	if (bChangedActor)
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetCombatActor);
	}
}

void UNinjaCombatViewModel::BindToAbilitySystem(const AActor* CombatActor)
{
	if (!IsValid(CombatActor))
	{
		return;
	}
	
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(CombatActor);
	if (IsValid(AbilitySystemComponent))
	{
		if (AbilitySystemComponent->GetAttributeSet(UNinjaCombatAttributeSet::StaticClass()))
		{
			BindAttributes(AbilitySystemComponent);
		}

		AbilitySystemComponentPtr = AbilitySystemComponent;
	}
	else if (const UWorld* World = CombatActor->GetWorld())
	{
		const FTimerDelegate TimerDelegate = FTimerDelegate::CreateUObject(this, &ThisClass::BindToAbilitySystem, CombatActor);
		World->GetTimerManager().SetTimerForNextTick(TimerDelegate);
	}
}

void UNinjaCombatViewModel::UnbindFromAbilitySystem()
{
	if (AbilitySystemComponentPtr.IsValid() && AbilitySystemComponentPtr->IsValidLowLevelFast())
	{
		for (TPair<FGameplayAttribute, FDelegateHandle>& Pair : AttributeHandles)
		{
			AbilitySystemComponentPtr->GetGameplayAttributeValueChangeDelegate(Pair.Key).Remove(Pair.Value);
			Pair.Value.Reset();
		}

		AttributeHandles.Empty();
		AbilitySystemComponentPtr.Reset();
	}
}

UAbilitySystemComponent* UNinjaCombatViewModel::GetAbilitySystemComponent() const
{
	if (AbilitySystemComponentPtr.IsValid() && AbilitySystemComponentPtr->IsValidLowLevelFast())
	{
		return AbilitySystemComponentPtr.Get();
	}

	return nullptr;
}

void UNinjaCombatViewModel::BindAttributes(UAbilitySystemComponent* AbilitySystemComponent)
{
	// Nothing by default.
}

void UNinjaCombatViewModel::BindAttribute(UAbilitySystemComponent* AbilitySystemComponent,
	const FGameplayAttribute& Attribute, const TFunction<void(float)>& SetterFunction)
{
	check(IsValid(AbilitySystemComponent));
	check(Attribute.IsValid());
	check(SetterFunction != nullptr);

	if (!AttributeHandles.Contains(Attribute))
	{
		// Track future changes.
		const FDelegateHandle& Handle = AbilitySystemComponent->GetGameplayAttributeValueChangeDelegate(Attribute).AddUObject(this, &ThisClass::OnAttributeChanged);
		AttributeHandles.Add(Attribute, Handle);
	}

	// Get current value.
	const float AttributeValue = AbilitySystemComponent->GetNumericAttribute(Attribute);
	SetterFunction(AttributeValue);	
}

void UNinjaCombatViewModel::OnAttributeChanged(const FOnAttributeChangeData& AttributeChangeData)
{
	// Nothing by default.
}

void UNinjaCombatViewModel::BindToCombatSystem(AActor* Actor)
{
	// Nothing by default.
}

void UNinjaCombatViewModel::UnbindFromCombatSystem(AActor* OldActor)
{
	// Nothing by default.
}

void UNinjaCombatViewModel::Reset()
{
	// Nothing by default.
}