// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Executions/CombatExecution_FirearmDamage.h"

#include "NinjaCombatSettings.h"
#include "AbilitySystem/NinjaCombatAttributeSet.h"
#include "AbilitySystem/Interfaces/CombatEffectContextProxyInterface.h"
#include "Components/NinjaCombatFirearmComponent.h"

UCombatExecution_FirearmDamage::UCombatExecution_FirearmDamage()
{
}

void UCombatExecution_FirearmDamage::Execute_Implementation(const FGameplayEffectCustomExecutionParameters& ExecutionParams, FGameplayEffectCustomExecutionOutput& OutExecutionOutput) const
{
	const FGameplayEffectSpec& Spec = ExecutionParams.GetOwningSpec();
	float PendingDamage = 0.f;
	
	const UNinjaCombatFirearmComponent* Firearm = Cast<UNinjaCombatFirearmComponent>(Spec.GetContext().GetSourceObject());
	if (IsValid(Firearm))
	{
		PendingDamage = Firearm->GetBasePelletDamage();
		if (IsFromNearBlast(Spec))
		{
			const float PelletCount = FMath::Max(Firearm->GetPelletsPerShot(), 1);
			PendingDamage *= PelletCount;
		}
	}
	
	if (PendingDamage > 0.f)
	{
		FGameplayModifierEvaluatedData Data;
		Data.Attribute = UNinjaCombatAttributeSet::GetPendingDamageAttribute();
		Data.ModifierOp = EGameplayModOp::Additive;
		Data.Magnitude = PendingDamage;	
	
		OutExecutionOutput.AddOutputModifier(Data);
		OutExecutionOutput.MarkConditionalGameplayEffectsToTrigger();
	}
}

bool UCombatExecution_FirearmDamage::IsFromNearBlast(const FGameplayEffectSpec& Spec)
{
	const ICombatEffectContextProxyInterface* Proxy = GetDefault<UNinjaCombatSettings>()->GetDefaultEffectContextProxy();
	if (!Proxy)
	{
		return false;
	}
	
	const FGameplayEffectContext* Context = Spec.GetContext().Get();
	if (!Context)
	{
		return false;
	}
	
	return Proxy->IsFromNearBlast(Context);
}