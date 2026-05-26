// Ninja Bear Studio Inc., all rights reserved.
#include "Damage/Outcomes/DamageOutcome_LastStand.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "AbilitySystem/Effects/CombatEffect_LastStand.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"

UDamageOutcome_LastStand::UDamageOutcome_LastStand()
{
	OutcomeTag = Tag_Combat_Damage_Outcome_LastStand; 
	bExecuteOnClients = false;
	LastStandEffectClass = UCombatEffect_LastStand::StaticClass();
}

bool UDamageOutcome_LastStand::HandleDamage_Implementation(UNinjaCombatManagerComponent* CombatManager,
	FDamageOutcomeContext& OutcomeContext) const
{
	if (!IsValid(CombatManager) || !OutcomeContext.NeedsFatalResolution())
	{
		return false;
	}

	if (!CombatManager->OwnerHasAuthority())
	{
		return false;
	}

	if (!CanResolveLastStand(CombatManager))
	{
		return false;
	}

	const UActorComponent* DamageManager = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(CombatManager->GetOwner());
	if (!UNinjaCombatFunctionLibrary::IsValidDamageManagerComponent(DamageManager))
	{
		return false;
	}

	if (ICombatDamageManagerInterface::Execute_IsDead(DamageManager))
	{
		return false;
	}

	COMBAT_LOG_ARGS(Verbose, "%s received fatal damage, triggering Last Stand: %s",
		*GetNameSafe(CombatManager->GetOwner()),
		*OutcomeContext.DamageEntry.CapturedSourceTags.ToStringSimple());

	CommitLastStand(CombatManager);

	OutcomeContext.ResolvedDamageEventTag = Tag_Combat_Event_Damage_Received;
	OutcomeContext.GameplayCueTags.AddTagFast(Tag_GameplayCue_Combat_LastStand);
	OutcomeContext.ResolveFatalHitAndStop();
	return true;
}

bool UDamageOutcome_LastStand::CanResolveLastStand(const UNinjaCombatManagerComponent* CombatManager)
{
	if (!IsValid(CombatManager))
	{
		return false;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = CombatManager->GetCachedAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent) || !CombatManager->OwnerHasAuthority())
	{
		return false;
	}

	// The default implementation for a last stand simply looks at the owner's attributes.
	//
	// You can actually go a long way with this implementation. Items in your inventory that provide a Last
	// Stand can simply add to these attributes when equipped. Abilities can execute a similar approach.
	//
	// Of course, you can fully rewrite this method if needed, to implement more specific needs.
	//
	const float LastStandCount = AbilitySystemComponent->GetNumericAttribute(UNinjaCombatAttributeSet::GetLastStandCountAttribute());
	const float LastStandHealth = AbilitySystemComponent->GetNumericAttribute(UNinjaCombatAttributeSet::GetLastStandHealthPercentAttribute());
	return LastStandCount > 0.f && LastStandHealth > 0.f;
}

void UDamageOutcome_LastStand::CommitLastStand(const UNinjaCombatManagerComponent* CombatManager) const
{
	UAbilitySystemComponent* AbilitySystemComponent = CombatManager->GetCachedAbilitySystemComponent();
	if (!IsValid(AbilitySystemComponent) || !CombatManager->OwnerHasAuthority())
	{
		return;
	}
	
	if (!IsValid(LastStandEffectClass))
	{
		COMBAT_LOG_ARGS(Verbose, "Combatant '%s' does not have a Last Stand Effect.", *GetNameSafe(CombatManager->GetOwner()));
		return;
	}
	
	const FGameplayEffectContextHandle EffectContext = AbilitySystemComponent->MakeEffectContext();
	const UGameplayEffect* GameplayEffect = LastStandEffectClass->GetDefaultObject<UGameplayEffect>();

	static constexpr float EffectLevel = 1.f;
	const FActiveGameplayEffectHandle Handle = AbilitySystemComponent->ApplyGameplayEffectToSelf(GameplayEffect, EffectLevel, EffectContext);
	if (Handle.WasSuccessfullyApplied())
	{
		COMBAT_LOG_ARGS(Verbose, "Combatant '%s' triggered Last Stand.", *GetNameSafe(CombatManager->GetOwner()));	
	}
}
