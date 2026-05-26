// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/ViewModel_StatusEffects.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "AbilitySystem/Effects/Components/GameplayEffectUIData_CombatStatus.h"
#include "UI/ViewModel/ViewModel_StatusEffect.h"

void UViewModel_StatusEffects::SetSortMode(const EStatusEffectSortMode NewSortMode)
{
	if (SortMode == NewSortMode)
	{
		return;
	}
	
	SortMode = NewSortMode;
	bSortedCacheDirty = true;
	Broadcast();
}

TArray<FActiveGameplayEffect> UViewModel_StatusEffects::GetActiveStatusEffects() const
{
	EnsureSortedCache();
	
	TArray<FActiveGameplayEffect> ActiveEffects;
	ActiveEffects.Reserve(CachedSortedEntries.Num());
	
	for (const FTrackedStatusEffectForCombatViewModel& Entry : CachedSortedEntries)
	{
		ActiveEffects.Add(Entry.Effect);
	}
	
	return ActiveEffects;
}

TArray<UViewModel_StatusEffect*> UViewModel_StatusEffects::GetStatusEffectsViewModels() const
{
	EnsureSortedCache();
	
	TArray<UViewModel_StatusEffect*> ActiveViewModels;
	ActiveViewModels.Reserve(CachedSortedEntries.Num());
	
	for (const FTrackedStatusEffectForCombatViewModel& Entry : CachedSortedEntries)
	{
		ActiveViewModels.Add(Entry.ViewModel);
	}
	
	return ActiveViewModels;
}

void UViewModel_StatusEffects::EnsureSortedCache() const
{
	if (!bSortedCacheDirty)
	{
		return;
	}

	CachedSortedEntries.Reset();
	StatusEffectInfo.GenerateValueArray(CachedSortedEntries);

	Algo::Sort(CachedSortedEntries, [this](const FTrackedStatusEffectForCombatViewModel& A, const FTrackedStatusEffectForCombatViewModel& B)
	{
		return SortMode == EStatusEffectSortMode::StartTimeDesc ? 
			A.StartTime > B.StartTime : A.StartTime < B.StartTime;
	});

	bSortedCacheDirty = false;
}

void UViewModel_StatusEffects::BindToAbilitySystem(const AActor* Owner)
{
	Super::BindToAbilitySystem(Owner);

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}
	
	WatchGameplayEffectEvents(AbilitySystemComponent);	
	RegisterActiveGameplayEffects(AbilitySystemComponent);
}

void UViewModel_StatusEffects::WatchGameplayEffectEvents(UAbilitySystemComponent* AbilitySystemComponent)
{
	check(IsValid(AbilitySystemComponent));

	// We need to track different events for auth/clients. These events will *not* trigger
	// on both (as of current version), so we need to deliberately bind to one or another.
	//
	if (AbilitySystemComponent->IsOwnerActorAuthoritative())
	{
		// For server, we have the "OnGameplayEffectAppliedDelegateToSelf" delegate.
		GameplayEffectAppliedDelegateHandle = AbilitySystemComponent->OnGameplayEffectAppliedDelegateToSelf
			.AddUObject(this, &ThisClass::HandleGameplayEffectApplied);
	}
	else
	{
		// For clients, we have another one, the "OnActiveGameplayEffectAddedDelegateToSelf" delegate.
		GameplayEffectAppliedDelegateHandle = AbilitySystemComponent->OnActiveGameplayEffectAddedDelegateToSelf
			.AddUObject(this, &ThisClass::HandleGameplayEffectApplied);
	}

	// Removal always triggers on both server/client versions.
	GameplayEffectRemovedDelegateHandle = AbilitySystemComponent->OnAnyGameplayEffectRemovedDelegate()
		.AddUObject(this, &ThisClass::HandleGameplayEffectRemoved);
}

void UViewModel_StatusEffects::RegisterActiveGameplayEffects(const UAbilitySystemComponent* AbilitySystemComponent)
{
	check(IsValid(AbilitySystemComponent));
	
	const FActiveGameplayEffectsContainer& ActiveGEs = AbilitySystemComponent->GetActiveGameplayEffects();
	TArray<FActiveGameplayEffectHandle> ActiveHandles = ActiveGEs.GetAllActiveEffectHandles();
	
	for (const FActiveGameplayEffectHandle& Handle : ActiveHandles)
	{
		const FActiveGameplayEffect* ActiveGameplayEffect = ActiveGEs.GetActiveGameplayEffect(Handle);
		if (ActiveGameplayEffect && IsEligibleStatusEffect(ActiveGameplayEffect->Spec))
		{
			AddStatusEffect(*ActiveGameplayEffect);
		}
	}
}

void UViewModel_StatusEffects::HandleGameplayEffectApplied(UAbilitySystemComponent* InstigatorAbilitySystemComponent,
	const FGameplayEffectSpec& GameplayEffectSpec, const FActiveGameplayEffectHandle ActiveGameplayEffectHandle)
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent))
	{
		return;
	}
	
	const FActiveGameplayEffect* ActiveGameplayEffect = AbilitySystemComponent->GetActiveGameplayEffect(ActiveGameplayEffectHandle);
	if (!ActiveGameplayEffect)
	{
		return;
	}

	if (IsEligibleStatusEffect(GameplayEffectSpec))
	{
		AddStatusEffect(*ActiveGameplayEffect);
	}
}

void UViewModel_StatusEffects::HandleGameplayEffectRemoved(const FActiveGameplayEffect& ActiveGameplayEffect)
{
	const TSubclassOf<UGameplayEffect> EffectClass = ActiveGameplayEffect.Spec.Def->GetClass();
	const UGameplayEffectUIData* Data = UAbilitySystemBlueprintLibrary::GetGameplayEffectUIData(EffectClass, UGameplayEffectUIData_CombatStatus::StaticClass());
	if (IsValid(Data))
	{
		RemoveStatusEffect(ActiveGameplayEffect);
	}
}

bool UViewModel_StatusEffects::IsEligibleStatusEffect(const FGameplayEffectSpec& GameplayEffectSpec) const
{
	const UGameplayEffect* GameplayEffect = GameplayEffectSpec.Def; 
	if (!IsValid(GameplayEffect))
	{
		return false;
	}
	
	const UGameplayEffectUIData* Data = UAbilitySystemBlueprintLibrary::GetGameplayEffectUIData(GameplayEffect->GetClass(), UGameplayEffectUIData_CombatStatus::StaticClass());
	return IsValid(Data);
}

void UViewModel_StatusEffects::AddStatusEffect(const FActiveGameplayEffect& ActiveGameplayEffect)
{
	const FActiveGameplayEffectHandle Handle = ActiveGameplayEffect.Handle;
	
	if (StatusEffectInfo.Contains(Handle))
	{
		// Since we cannot only change specific data in the active struct, just recreate it.
		// We'll remove manually since we don't want to broadcast the new data just yet.
		//
		StatusEffectInfo.Remove(Handle);
	}
	
	UViewModel_StatusEffect* ViewModel = NewObject<UViewModel_StatusEffect>(this);
	ViewModel->InitializeFromActiveGameplayEffect(ActiveGameplayEffect);
	
	FTrackedStatusEffectForCombatViewModel NewEntry;
	NewEntry.StartTime = ActiveGameplayEffect.StartWorldTime;
	NewEntry.Effect = ActiveGameplayEffect;
	NewEntry.ViewModel = ViewModel;
	
	StatusEffectInfo.Add(Handle, NewEntry);
	bSortedCacheDirty = true;
	
	Broadcast();
}

void UViewModel_StatusEffects::RemoveStatusEffect(const FActiveGameplayEffect& ActiveGameplayEffect)
{
	StatusEffectInfo.Remove(ActiveGameplayEffect.Handle);
	bSortedCacheDirty = true;
	
	Broadcast();	
}

void UViewModel_StatusEffects::Broadcast()
{
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetActiveStatusEffects);
	UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetStatusEffectsViewModels);
}

void UViewModel_StatusEffects::UnbindFromAbilitySystem()
{
	UAbilitySystemComponent* CurrentASC = GetAbilitySystemComponent();
	if (IsValid(CurrentASC))
	{
		CurrentASC->OnGameplayEffectAppliedDelegateToSelf.Remove(GameplayEffectAppliedDelegateHandle);
		CurrentASC->OnActiveGameplayEffectAddedDelegateToSelf.Remove(GameplayEffectAppliedDelegateHandle);
		CurrentASC->OnAnyGameplayEffectRemovedDelegate().Remove(GameplayEffectRemovedDelegateHandle);
		
		GameplayEffectAppliedDelegateHandle.Reset();
		GameplayEffectRemovedDelegateHandle.Reset();
	}
	
	Super::UnbindFromAbilitySystem();
}

void UViewModel_StatusEffects::Reset()
{
	StatusEffectInfo.Reset();
	CachedSortedEntries.Reset();
	bSortedCacheDirty = true;
	
	Super::Reset();
}
