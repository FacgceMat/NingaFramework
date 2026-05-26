// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/NinjaCombatAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatSettings.h"
#include "NinjaCombatTags.h"
#include "AbilitySystem/Effects/CombatEffect_Mitigation.h"
#include "AbilitySystem/Proxies/NinjaCombatEffectContextProxy.h"
#include "Interfaces/Components/CombatDamageManagerInterface.h"
#include "Net/UnrealNetwork.h"

UNinjaCombatAttributeSet::UNinjaCombatAttributeSet()
{
	BlockHealthRegenerationTags = 0;
	BlockStaminaRegenerationTags = 0;
	BlockManaRegenerationTags = 0;
}

void UNinjaCombatAttributeSet::InitMaxHealth(const float NewVal)
{
	MaxHealth.SetBaseValue(NewVal);
	MaxHealth.SetCurrentValue(NewVal);
	RecalculateTotalHealth();
}

void UNinjaCombatAttributeSet::InitMaxHealthAdd(const float NewVal)
{
	MaxHealthAdd.SetBaseValue(NewVal);
	MaxHealthAdd.SetCurrentValue(NewVal);
	RecalculateTotalHealth();
}

void UNinjaCombatAttributeSet::InitMaxHealthPercent(const float NewVal)
{
	MaxHealthPercent.SetBaseValue(NewVal);
	MaxHealthPercent.SetCurrentValue(NewVal);
	RecalculateTotalHealth();
}

void UNinjaCombatAttributeSet::InitMaxStamina(const float NewVal)
{
	MaxStamina.SetBaseValue(NewVal);
	MaxStamina.SetCurrentValue(NewVal);
	RecalculateTotalStamina();
}

void UNinjaCombatAttributeSet::InitMaxStaminaAdd(const float NewVal)
{
	MaxStaminaAdd.SetBaseValue(NewVal);
	MaxStaminaAdd.SetCurrentValue(NewVal);
	RecalculateTotalStamina();
}

void UNinjaCombatAttributeSet::InitMaxStaminaPercent(const float NewVal)
{
	MaxStaminaPercent.SetBaseValue(NewVal);
	MaxStaminaPercent.SetCurrentValue(NewVal);
	RecalculateTotalStamina();
}

void UNinjaCombatAttributeSet::InitMaxMagic(const float NewVal)
{
	MaxMagic.SetBaseValue(NewVal);
	MaxMagic.SetCurrentValue(NewVal);
	RecalculateTotalMagic();
}

void UNinjaCombatAttributeSet::InitMaxMagicAdd(const float NewVal)
{
	MaxMagicAdd.SetBaseValue(NewVal);
	MaxMagicAdd.SetCurrentValue(NewVal);
	RecalculateTotalMagic();
}

void UNinjaCombatAttributeSet::InitMaxMagicPercent(const float NewVal)
{
	MaxMagicPercent.SetBaseValue(NewVal);
	MaxMagicPercent.SetCurrentValue(NewVal);
	RecalculateTotalMagic();
}

void UNinjaCombatAttributeSet::InitFromMetaDataTable(const UDataTable* DataTable)
{
	Super::InitFromMetaDataTable(DataTable);
	RecalculateTotalHealth();
	RecalculateTotalStamina();
	RecalculateTotalMagic();
}

void UNinjaCombatAttributeSet::RecalculateTotalHealth()
{
	float AbsoluteValue = GetAbsoluteMaxHealth();

	MaxHealthTotal.SetBaseValue(AbsoluteValue);
	MaxHealthTotal.SetCurrentValue(AbsoluteValue);	
	
	const FGameplayAttribute& HealthAttribute = GetMaxHealthTotalAttribute();
	HealthAttribute.SetNumericValueChecked(AbsoluteValue, this);
}

void UNinjaCombatAttributeSet::RecalculateTotalStamina()
{
	float AbsoluteValue = GetAbsoluteMaxStamina();

	MaxStaminaTotal.SetBaseValue(AbsoluteValue);
	MaxStaminaTotal.SetCurrentValue(AbsoluteValue);

	const FGameplayAttribute& StaminaAttribute = GetMaxStaminaTotalAttribute();
	StaminaAttribute.SetNumericValueChecked(AbsoluteValue, this);	
}

void UNinjaCombatAttributeSet::RecalculateTotalMagic()
{
	float AbsoluteValue = GetAbsoluteMaxMagic();

	MaxMagicTotal.SetBaseValue(AbsoluteValue);
	MaxMagicTotal.SetCurrentValue(AbsoluteValue);

	const FGameplayAttribute& MagicAttribute = GetMaxMagicTotalAttribute();
	MagicAttribute.SetNumericValueChecked(AbsoluteValue, this);
}

void UNinjaCombatAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, const float OldValue, const float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute() || Attribute == GetMaxHealthAddAttribute() || Attribute == GetMaxHealthPercentAttribute())
	{
		RecalculateFromAttributeChange(GetHealthAttribute(), GetMaxHealthAttribute(), GetMaxHealthAddAttribute(),
			GetMaxHealthPercentAttribute(), GetMaxHealthTotalAttribute(), Attribute, NewValue);
	}
	else if (Attribute == GetMaxStaminaAttribute() || Attribute == GetMaxStaminaAddAttribute() || Attribute == GetMaxStaminaPercentAttribute())
	{
		RecalculateFromAttributeChange(GetStaminaAttribute(), GetMaxStaminaAttribute(), GetMaxStaminaAddAttribute(),
			GetMaxStaminaPercentAttribute(), GetMaxStaminaTotalAttribute(), Attribute, NewValue);
	}
	else if (Attribute == GetMaxMagicAttribute() || Attribute == GetMaxMagicAddAttribute() || Attribute == GetMaxMagicPercentAttribute())
	{
		RecalculateFromAttributeChange(GetMagicAttribute(), GetMaxMagicAttribute(), GetMaxMagicAddAttribute(),
			GetMaxMagicPercentAttribute(), GetMaxMagicTotalAttribute(), Attribute, NewValue);
	}
	else if (Attribute == GetMaxAbsorptionAttribute())
	{
		RecalculateFromAttributeChange(GetAbsorptionAttribute(), GetMaxAbsorptionAttribute(), NewValue);
	}	
}

void UNinjaCombatAttributeSet::RecalculateFromAttributeChange(const FGameplayAttribute Current, const FGameplayAttribute Max, const float NewValue)
{
	const float CurrentValue = Current.GetNumericValue(this);
	const float MaxValue = Max.GetNumericValue(this);
	
	UAbilitySystemComponent* AbilityComponent = GetOwningAbilitySystemComponent();
	if (ensure(AbilityComponent))
	{
		AbilityComponent->ApplyModToAttribute(Max, EGameplayModOp::Override, MaxValue);

		if (CurrentValue < 0.f || CurrentValue > MaxValue)
		{
			const float ClampedValue = FMath::Clamp(CurrentValue, 0.f, MaxValue);
			AbilityComponent->ApplyModToAttribute(Current, EGameplayModOp::Override, ClampedValue);	
		}
	}	
}

void UNinjaCombatAttributeSet::RecalculateFromAttributeChange(const FGameplayAttribute Current, const FGameplayAttribute Base,
	const FGameplayAttribute Add, const FGameplayAttribute Percent, const FGameplayAttribute Total, 
	const FGameplayAttribute Changed, const float NewValue)
{
	const float CurrentValue = Current.GetNumericValue(this);
	const float BaseValue = Changed == Base ? NewValue : Base.GetNumericValue(this);
	const float AddValue = Changed == Add ? NewValue : Add.GetNumericValue(this);
	const float PercentValue = Changed == Percent ? NewValue : Percent.GetNumericValue(this);
	const float TotalValue = GetAbsoluteValue_Internal(BaseValue, AddValue, PercentValue);

	UAbilitySystemComponent* AbilityComponent = GetOwningAbilitySystemComponent();
	if (ensure(AbilityComponent))
	{
		AbilityComponent->ApplyModToAttribute(Total, EGameplayModOp::Override, TotalValue);

		if (CurrentValue < 0.f || CurrentValue > TotalValue)
		{
			const float ClampedValue = FMath::Clamp(CurrentValue, 0.f, TotalValue);
			AbilityComponent->ApplyModToAttribute(Current, EGameplayModOp::Override, ClampedValue);	
		}
	}
}

void UNinjaCombatAttributeSet::AdjustAttributeForMaxValueChange(const FGameplayAttributeData& AffectedAttribute,
	const FGameplayAttributeData& MaxAttribute, const float NewMaxValue,
	const FGameplayAttribute& AffectedAttributeProperty) const
{
	UAbilitySystemComponent* AbilityComponent = GetOwningAbilitySystemComponent();
	if (ensure(AbilityComponent))
	{
		const float CurrentMaxValue = MaxAttribute.GetCurrentValue();
		if (!FMath::IsNearlyEqual(CurrentMaxValue, NewMaxValue))
		{
			const float CurrentValue = AffectedAttribute.GetCurrentValue();
			const float NewDelta = CurrentMaxValue > 0.f ? CurrentValue * NewMaxValue / CurrentMaxValue - CurrentValue : NewMaxValue;
			AbilityComponent->ApplyModToAttributeUnsafe(AffectedAttributeProperty, EGameplayModOp::Additive, NewDelta);
		}
	}	
}

void UNinjaCombatAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		const float ClampedHealth = FMath::Clamp(GetHealth(), 0.f, GetMaxHealthTotal()); 
		SetHealth(ClampedHealth);
		AddOrRemoveLooseGameplayTag(Tag_Combat_Effect_Cancel_Regeneration_Health, GetHealth(), GetMaxHealthTotal(), BlockHealthRegenerationTags);
	}
	else if (Data.EvaluatedData.Attribute == GetHealthRegenRateAttribute())
	{
		const float PositiveHealthRegenRate = FMath::Max(GetHealthRegenRate(), 0.f);
		SetHealthRegenRate(PositiveHealthRegenRate);
	}	
	else if (Data.EvaluatedData.Attribute == GetStaminaAttribute())
	{
		const float ClampedStamina = FMath::Clamp(GetStamina(), 0.f, GetMaxStaminaTotal()); 
		SetStamina(ClampedStamina);
		AddOrRemoveLooseGameplayTag(Tag_Combat_Effect_Cancel_Regeneration_Stamina, GetStamina(), GetMaxStaminaTotal(), BlockStaminaRegenerationTags);
	}
	else if (Data.EvaluatedData.Attribute == GetStaminaRegenRateAttribute())
	{
		const float PositiveStaminaRegenRate = FMath::Max(GetStaminaRegenRate(), 0.f);
		SetStaminaRegenRate(PositiveStaminaRegenRate);
	}		
	else if (Data.EvaluatedData.Attribute == GetMagicAttribute())
	{
		const float ClampedMagic = FMath::Clamp(GetMagic(), 0.f, GetMaxMagicTotal()); 
		SetMagic(ClampedMagic);
		AddOrRemoveLooseGameplayTag(Tag_Combat_Effect_Cancel_Regeneration_Magic, GetMagic(), GetMaxMagicTotal(), BlockManaRegenerationTags);
	}
	else if (Data.EvaluatedData.Attribute == GetMagicRegenRateAttribute())
	{
		const float PositiveMagicRegenRate = FMath::Max(GetMagicRegenRate(), 0.f);
		SetMagicRegenRate(PositiveMagicRegenRate);
	}	
	else if (Data.EvaluatedData.Attribute == GetBaseDamageAttribute())
	{
		const float PositiveBaseDamage = FMath::Max(GetBaseDamage(), 0.f);
		SetBaseDamage(PositiveBaseDamage);
	}
	else if (Data.EvaluatedData.Attribute == GetCriticalHitChanceAttribute())
	{
		const float ClampedMagicCriticalHitChance = FMath::Clamp(GetCriticalHitChance(), 0.f, 1.f); 
		SetCriticalHitChance(ClampedMagicCriticalHitChance);
	}
	else if (Data.EvaluatedData.Attribute == GetCriticalHitMultiplierAttribute())
	{
		const float PositiveCriticalHitMultiplier = FMath::Max(GetCriticalHitMultiplier(), 0.f);
		SetCriticalHitMultiplier(PositiveCriticalHitMultiplier);
	}
	else if (Data.EvaluatedData.Attribute == GetArmorReductionAttribute())
	{
		const float PositiveArmorReduction = FMath::Max(GetArmorReduction(), 0.f);
		SetArmorReduction(PositiveArmorReduction);
	}
	else if (Data.EvaluatedData.Attribute == GetBlockChanceAttribute())
	{
		const float ClampedBlockChance = FMath::Clamp(GetBlockChance(), 0.f, 1.f); 
		SetBlockChance(ClampedBlockChance);
	}	
	else if (Data.EvaluatedData.Attribute == GetBlockMitigationAttribute())
	{
		const float ClampedBlockMitigation = FMath::Clamp(GetBlockMitigation(), 0.f, 1.f); 
		SetBlockMitigation(ClampedBlockMitigation);
	}
	else if (Data.EvaluatedData.Attribute == GetBlockStaminaCostRateAttribute())
	{
		const float PositiveBlockStaminaCostRate = FMath::Max(GetBlockStaminaCostRate(), 0.f);
		SetBlockStaminaCostRate(PositiveBlockStaminaCostRate);
	}	
	else if (Data.EvaluatedData.Attribute == GetDefenseChanceAttribute())
	{
		const float ClampedDefenseChance = FMath::Clamp(GetDefenseChance(), 0.f, 1.f); 
		SetDefenseChance(ClampedDefenseChance);
	}	
	else if (Data.EvaluatedData.Attribute == GetDefenseMitigationAttribute())
	{
		const float ClampedDefenseMitigation = FMath::Clamp(GetDefenseMitigation(), 0.f, 1.f); 
		SetDefenseMitigation(ClampedDefenseMitigation);
	}
	else if (Data.EvaluatedData.Attribute == GetDefenseStaminaCostRateAttribute())
	{
		const float PositiveDefenseStaminaCostRate = FMath::Max(GetDefenseStaminaCostRate(), 0.f);
		SetDefenseStaminaCostRate(PositiveDefenseStaminaCostRate);
	}
	else if (Data.EvaluatedData.Attribute == GetPoiseDamageAttribute())
	{
		const float ClampedPoiseDamage = FMath::Clamp(GetPoiseDamage(), 0.f, GetPoise()); 
		SetPoiseDamage(ClampedPoiseDamage);
	}	
	else if (Data.EvaluatedData.Attribute == GetPendingDamageAttribute())
	{
		HandleIncomingDamage(Data);
		SetPendingDamage(0.f);
	}
	else if (Data.EvaluatedData.Attribute == GetAbsorptionAttribute())
	{
		const float ClampedAbsorption = FMath::Clamp(GetAbsorption(), 0.f, GetMaxAbsorption());
		SetAbsorption(ClampedAbsorption);
	}
	else if (Data.EvaluatedData.Attribute == GetMaxHealthAttribute() || Data.EvaluatedData.Attribute == GetMaxHealthAddAttribute() || Data.EvaluatedData.Attribute == GetMaxHealthPercentAttribute())
	{
		RecalculateTotalHealth();
	}
	else if (Data.EvaluatedData.Attribute == GetMaxStaminaAttribute() || Data.EvaluatedData.Attribute == GetMaxStaminaAddAttribute() || Data.EvaluatedData.Attribute == GetMaxStaminaPercentAttribute())
	{
		RecalculateTotalStamina();
	}
	else if (Data.EvaluatedData.Attribute == GetMaxMagicAttribute() || Data.EvaluatedData.Attribute == GetMaxMagicAddAttribute() || Data.EvaluatedData.Attribute == GetMaxMagicPercentAttribute())
	{
		RecalculateTotalMagic();
	}
}

void UNinjaCombatAttributeSet::HandleIncomingDamage(const FGameplayEffectModCallbackData& Data)
{
	const AActor* TargetActor = Data.Target.AbilityActorInfo->AvatarActor.Get();
	check(IsValid(TargetActor));
	
	const UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(TargetActor);
	if (IsValid(DamageComponent) && ensure(DamageComponent->Implements<UCombatDamageManagerInterface>()))
	{
		FDamageCalculationInput Input;
		InitializeDamageCalculationInput(Data, Input);

		FDamageCalculationOutput Output = FDamageCalculationOutput(Input); 
		ICombatDamageManagerInterface::Execute_CalculateDamage(DamageComponent, Input, Output);

		if (!Output.bIsCancelled)
		{
			// Unless the damage was fully canceled, we'll apply the damage, even for zero damage.
			// Zero damage should still trigger reactions, it just means a very good mitigation.
			ApplyDamage(Data, Output);	
		}
	}
}

void UNinjaCombatAttributeSet::InitializeDamageCalculationInput(const FGameplayEffectModCallbackData& Data, FDamageCalculationInput& Input) const
{
	Input.DamageInstigator = Data.EffectSpec.GetContext().GetInstigator();
	Input.TargetActor = Data.Target.AbilityActorInfo->AvatarActor.Get();
	Input.Damage = Data.EvaluatedData.Attribute.GetNumericValue(this);
	Input.SetHitResult(Data.EffectSpec.GetContext().GetHitResult());
	
	const FGameplayTagContainer* AggregatedSourceTags = Data.EffectSpec.CapturedSourceTags.GetAggregatedTags();
	if (AggregatedSourceTags != nullptr)
	{
		Input.SourceTags = *AggregatedSourceTags;
	}

	const FGameplayTagContainer* AggregatedTargetTags = Data.EffectSpec.CapturedTargetTags.GetAggregatedTags();
	if (AggregatedTargetTags != nullptr)
	{
		Input.TargetTags = *AggregatedTargetTags;
	}
	
	const UAbilitySystemComponent* AbilityComponent = GetOwningAbilitySystemComponent();
	if (AbilityComponent)
	{
		const TArray<UAttributeSet*>& AttributeSets = AbilityComponent->GetSpawnedAttributes();
		for (const UAttributeSet* AttributeSet : AttributeSets)
		{
			if (IsValid(AttributeSet) && AttributeSet->Implements<UCombatMitigationAttributeSet>())
			{
				const TArray<FGameplayAttribute> Attributes = Execute_GetAttributesRelevantForDamageMitigation(AttributeSet);
				for (const FGameplayAttribute& Attribute : Attributes)
				{
					const float Value = Attribute.GetNumericValue(AttributeSet);
					Input.AttributeSnapshot.Add(Attribute, Value);
				}
			}			
		}
	}
}

void UNinjaCombatAttributeSet::ApplyDamage(const FGameplayEffectModCallbackData& Data, const FDamageCalculationOutput& Output)
{
	AActor* TargetActor = Data.Target.AbilityActorInfo->AvatarActor.Get();
	check(IsValid(TargetActor));
	
	UActorComponent* DamageComponent = UNinjaCombatFunctionLibrary::GetDamageManagerComponent(TargetActor);
	UAbilitySystemComponent* AbilityComponent = GetOwningAbilitySystemComponent();
	
	if (!IsValid(DamageComponent) || !IsValid(AbilityComponent))
	{
		return;
	}
	
	const TSubclassOf<UCombatEffect_Mitigation> MitigationEffectClass = GetDefault<UNinjaCombatSettings>()->MitigationEffectClass;
	if (MitigationEffectClass == nullptr)
	{
		return;
	}
	
	const float Damage = Output.GetAppliedDamage();
	const float StaminaMitigationCost = Output.GetResourceCost(GetStaminaAttribute());
	const float PreviousHealth = GetHealth();
	const float PreviousStamina = GetStamina();
	const float DamageAbsorbed = Output.GetMitigationByTag(Tag_Combat_Damage_Mitigation_Absorption);
	const UCombatEffect_Mitigation* MitigationEffect = GetDefault<UCombatEffect_Mitigation>(MitigationEffectClass);

	if (!IsValid(MitigationEffect))
	{
		return;
	}

	const ICombatEffectContextProxyInterface* Proxy = GetDefault<UNinjaCombatSettings>()->GetDefaultEffectContextProxy();
	if (Proxy == nullptr)
	{
		COMBAT_LOG(Error, "No usable effect proxy for Combat Attribute Set!");
		return;
	}
	
	const FGameplayEffectSpec& Spec = Data.EffectSpec;
	const bool bIsStaggered = GetPoiseDamage() == GetPoise() || IsStaggerFromParry(Data);

	FGameplayEffectSpec& ModifiableSpec = const_cast<FGameplayEffectSpec&>(Spec);
	if (Output.bIsBlocked && !Output.bIsBreaker) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Blocked); }
	if (Output.bIsBreaker) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Breaker); }
	if (Output.bIsFatal) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Fatal); }
	if (Output.bIsInvulnerable) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Invulnerable); }
	if (Output.bIsFullyAbsorbed) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Absorption_Full); }
	if (Output.bIsPartiallyAbsorbed) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Absorption_Partial); }
	if (Output.bHasDepletedAbsorption) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Absorption_Depleted); }
	if (bIsStaggered) { ModifiableSpec.AddDynamicAssetTag(Tag_Combat_Effect_Damage_Stagger); }

	FGameplayEffectContext* EffectContext = ModifiableSpec.GetContext().Get();
	Proxy->SetPreviousHealthOnTarget(EffectContext, PreviousHealth);
	Proxy->SetPreviousStaminaOnTarget(EffectContext, PreviousStamina);
	Proxy->SetDamageApplied(EffectContext, Damage);
	Proxy->SetDamageAbsorbed(EffectContext, DamageAbsorbed);
	Proxy->SetMitigationCost(EffectContext, StaminaMitigationCost);

	const FGameplayEffectContextHandle Context = Data.EffectSpec.GetContext();
	
	const FGameplayEffectSpecHandle SpecHandle = AbilityComponent->MakeOutgoingSpec(MitigationEffectClass, 1.f, Context);
	if (SpecHandle.IsValid() && SpecHandle.Data.IsValid())
	{
		FGameplayEffectSpec* MitigationSpec = SpecHandle.Data.Get();
		
		const TMap<FGameplayAttribute, float> ResourceCosts = Output.GetAggregatedResourceCosts();
		for (const TPair<FGameplayAttribute, float>& Pair : ResourceCosts)
		{
			const FGameplayTag* DataTag = MitigationEffect->AttributeToDataTagMap.Find(Pair.Key);
			if (DataTag && DataTag->IsValid() && !FMath::IsNearlyZero(Pair.Value))
			{
				MitigationSpec->SetSetByCallerMagnitude(*DataTag, -Pair.Value);
			}
		}
		
		AbilityComponent->ApplyGameplayEffectSpecToSelf(*MitigationSpec);
	}
	
	ICombatDamageManagerInterface::Execute_RegisterDamageReceived(DamageComponent, ModifiableSpec);			
}


void UNinjaCombatAttributeSet::TrySetAttribute(const FGameplayAttribute Attribute, float& NewValue, const bool bDirectly)
{
	if (!Attribute.IsValid())
	{
		return;
	}
	
	const float CurrentValue = Attribute.GetNumericValue(this);
	if (FMath::IsNearlyEqual(CurrentValue, NewValue))
	{
		return;
	}
	
	if (bDirectly)
	{
		Attribute.SetNumericValueChecked(NewValue, this);
	}
	else
	{
		GetOwningAbilitySystemComponent()->SetNumericAttributeBase(Attribute, NewValue);
	}	
}

bool UNinjaCombatAttributeSet::IsStaggerFromParry(const FGameplayEffectModCallbackData& Data) const
{
	bool bIsParryAttack = false;
	bool bEnemyInParryWindow = false;
	
	const FGameplayTagContainer* AggregatedSourceTags = Data.EffectSpec.CapturedSourceTags.GetAggregatedTags();
	if (AggregatedSourceTags != nullptr)
	{
		bIsParryAttack = AggregatedSourceTags->HasTagExact(Tag_Combat_Ability_Parry);
	}

	const FGameplayTagContainer* AggregatedTargetTags = Data.EffectSpec.CapturedTargetTags.GetAggregatedTags();
	if (AggregatedTargetTags != nullptr)
	{
		bEnemyInParryWindow = AggregatedTargetTags->HasTagExact(Tag_Combat_State_Parry_Victim);
	}
	
	return bIsParryAttack && bEnemyInParryWindow;
}

float UNinjaCombatAttributeSet::GetAbsoluteMaxHealth() const
{
	return GetAbsoluteValue_Internal(GetMaxHealth(), GetMaxHealthAdd(), GetMaxHealthPercent());
}

float UNinjaCombatAttributeSet::GetAbsoluteMaxStamina() const
{
	return GetAbsoluteValue_Internal(GetMaxStamina(), GetMaxStaminaAdd(), GetMaxStaminaPercent());
}

float UNinjaCombatAttributeSet::GetAbsoluteMaxMagic() const
{
	return GetAbsoluteValue_Internal(GetMaxMagic(), GetMaxMagicAdd(), GetMaxMagicPercent());
}

TArray<FGameplayAttribute> UNinjaCombatAttributeSet::GetAttributesRelevantForDamageMitigation_Implementation() const
{
	TArray<FGameplayAttribute> Attributes;

	// Core Resources
	Attributes.Add(GetHealthAttribute());
	Attributes.Add(GetStaminaAttribute());
	Attributes.Add(GetMagicAttribute());

	// Block
	Attributes.Add(GetBlockChanceAttribute());
	Attributes.Add(GetBlockMitigationAttribute());
	Attributes.Add(GetBlockLimitAttribute());
	Attributes.Add(GetBlockStaminaCostRateAttribute());

	// Defense
	Attributes.Add(GetDefenseChanceAttribute());
	Attributes.Add(GetDefenseMitigationAttribute());
	Attributes.Add(GetDefenseLimitAttribute());
	Attributes.Add(GetDefenseStaminaCostRateAttribute());

	// Armor
	Attributes.Add(GetArmorReductionAttribute());

	// Absorption
	Attributes.Add(GetAbsorptionAttribute());
	
	// Last Stand
	Attributes.Add(GetLastStandCountAttribute());
	Attributes.Add(GetLastStandHealthPercentAttribute());
	
	return Attributes;	
}

float UNinjaCombatAttributeSet::GetAbsoluteValue_Internal(const float Base, const float Add, const float Percent) const
{
	const float SafePercent = Percent != 0.f ? Percent : 1.f;
	return (Base + Add) * SafePercent;
}

void UNinjaCombatAttributeSet::AddOrRemoveLooseGameplayTag(const FGameplayTag Tag, const float Value, const float MaxValue, int32& TagCount) const
{
	UAbilitySystemComponent* OwnerASC = GetOwningAbilitySystemComponent();
	if (IsValid(OwnerASC))
	{
		if (Value >= MaxValue && TagCount == 0)
		{
			OwnerASC->AddLooseGameplayTag(Tag);
			TagCount++;
		}
		else if (TagCount > 0)
		{
			OwnerASC->RemoveLooseGameplayTag(Tag, TagCount);
			TagCount--;
		}
	}	
}

void UNinjaCombatAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxHealth, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxHealthAdd, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxHealthPercent, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, HealthRegenRate, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Stamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxStamina, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxStaminaAdd, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxStaminaPercent, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, StaminaCost, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, StaminaRegenRate, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, StaminaRegenDelay, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Magic, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxMagic, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxMagicAdd, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxMagicPercent, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MagicCost, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MagicRegenRate, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MagicRegenDelay, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BaseDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BaseDamageBonus, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BaseDamageReduction, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, CriticalHitChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, CriticalHitMultiplier, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockMitigation, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockAngle, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockLimit, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockStaminaCostRate, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockStaminaCost, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, BlockCooldown, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, EvadeStaminaCost, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, EvadeCooldown, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, DefenseChance, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, DefenseMitigation, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, DefenseLimit, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, DefenseStaminaCostRate, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, ArmorReduction, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Absorption, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, MaxAbsorption, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, LastStandCount, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, LastStandHealthPercent, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, Poise, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, PoiseDamage, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, PoiseRecovery, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, PoiseRecoveryInterval, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, StaggerDuration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, RiposteWindowDuration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, RiposteDamageBonusMultiplier, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, KnockDownDuration, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(ThisClass, KnockOutHealthPercent, COND_None, REPNOTIFY_Always);
}

void UNinjaCombatAttributeSet::OnRep_Health(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Health, OldValue);
	AddOrRemoveLooseGameplayTag(Tag_Combat_Effect_Cancel_Regeneration_Health, GetHealth(), GetMaxHealthTotal(), BlockHealthRegenerationTags);
}

void UNinjaCombatAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxHealthTotal();
	RecalculateTotalHealth();

	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealth, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealthTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MaxHealthAdd(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxHealthTotal();
	RecalculateTotalHealth();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealthAdd, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealthTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MaxHealthPercent(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxHealthTotal();
	RecalculateTotalHealth();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealthPercent, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxHealthTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_HealthRegenRate(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, HealthRegenRate, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_Stamina(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Stamina, OldValue);
	AddOrRemoveLooseGameplayTag(Tag_Combat_Effect_Cancel_Regeneration_Stamina, GetStamina(), GetMaxStaminaTotal(), BlockStaminaRegenerationTags);
}

void UNinjaCombatAttributeSet::OnRep_MaxStamina(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxStaminaTotal();
	RecalculateTotalStamina();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStamina, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStaminaTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MaxStaminaAdd(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxStaminaTotal();
	RecalculateTotalStamina();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStaminaAdd, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStaminaTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MaxStaminaPercent(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxStaminaTotal();
	RecalculateTotalStamina();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStaminaPercent, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxStaminaTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_StaminaCost(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, StaminaCost, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_StaminaRegenRate(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, StaminaRegenRate, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_StaminaRegenDelay(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, StaminaRegenDelay, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_Magic(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Magic, OldValue);
	AddOrRemoveLooseGameplayTag(Tag_Combat_Effect_Cancel_Regeneration_Magic, GetMagic(), GetMaxMagicTotal(), BlockManaRegenerationTags);
}

void UNinjaCombatAttributeSet::OnRep_MaxMagic(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxMagicTotal();
	RecalculateTotalMagic();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMagic, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMagicTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MaxMagicAdd(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxMagicTotal();
	RecalculateTotalMagic();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMagicAdd, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMagicTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MaxMagicPercent(const FGameplayAttributeData& OldValue)
{
	const float OldTotal = GetMaxMagicTotal();
	RecalculateTotalMagic();
	
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMagicPercent, OldValue);
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxMagicTotal, OldTotal);
}

void UNinjaCombatAttributeSet::OnRep_MagicCost(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MagicCost, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_MagicRegenRate(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MagicRegenRate, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_MagicRegenDelay(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MagicRegenDelay, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BaseDamage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BaseDamage, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BaseDamageBonus(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BaseDamageBonus, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BaseDamageReduction(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BaseDamageReduction, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_CriticalHitChance(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, CriticalHitChance, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_CriticalHitMultiplier(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, CriticalHitMultiplier, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BlockChance(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockChance, OldValue);	
}

void UNinjaCombatAttributeSet::OnRep_BlockMitigation(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockMitigation, OldValue);	
}

void UNinjaCombatAttributeSet::OnRep_BlockAngle(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockAngle, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BlockLimit(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockLimit, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BlockStaminaCostRate(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockStaminaCostRate, OldValue);	
}

void UNinjaCombatAttributeSet::OnRep_BlockStaminaCost(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockStaminaCost, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_BlockCooldown(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, BlockCooldown, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_EvadeStaminaCost(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, EvadeStaminaCost, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_EvadeCooldown(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, EvadeCooldown, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_DefenseChance(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, DefenseChance, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_DefenseMitigation(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, DefenseMitigation, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_DefenseLimit(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, DefenseLimit, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_DefenseStaminaCostRate(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, DefenseStaminaCostRate, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_ArmorReduction(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, ArmorReduction, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_Absorption(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Absorption, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_MaxAbsorption(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, MaxAbsorption, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_LastStandCount(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, LastStandCount, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_LastStandHealthPercent(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, LastStandHealthPercent, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_Poise(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, Poise, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_PoiseDamage(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, PoiseDamage, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_PoiseRecovery(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, PoiseRecovery, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_PoiseRecoveryInterval(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, PoiseRecoveryInterval, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_StaggerDuration(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, StaggerDuration, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_RiposteWindowDuration(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, RiposteWindowDuration, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_RiposteDamageBonusMultiplier(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, RiposteDamageBonusMultiplier, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_KnockDownDuration(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, KnockDownDuration, OldValue);
}

void UNinjaCombatAttributeSet::OnRep_KnockDownHealthPercent(const FGameplayAttributeData& OldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(ThisClass, KnockOutHealthPercent, OldValue);
}
