// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Types/FNinjaCombatGameplayEffectContext.h"

FNinjaCombatGameplayEffectContext* FNinjaCombatGameplayEffectContext::ExtractEffectContext(
	FGameplayEffectContextHandle Handle)
{
	FGameplayEffectContext* BaseEffectContext = Handle.Get();
	if (BaseEffectContext != nullptr && BaseEffectContext->GetScriptStruct()->IsChildOf(StaticStruct()))
	{
		return static_cast<FNinjaCombatGameplayEffectContext*>(BaseEffectContext);
	}

	return nullptr;
}

void FNinjaCombatGameplayEffectContext::SetFromNearBlast(const bool bNewFromNearBlast)
{
	bFromNearBlast = bNewFromNearBlast;	
}

void FNinjaCombatGameplayEffectContext::SetPreviousHealthOnTarget(const float NewPreviousHealthOnTarget)
{
	if (NewPreviousHealthOnTarget > 0.f)
	{
		PreviousHealthOnTarget = NewPreviousHealthOnTarget;
		bHasPreviousHealthOnTarget = true;	
	}
}

void FNinjaCombatGameplayEffectContext::SetPreviousStaminaOnTarget(const float NewPreviousStaminaOnTarget)
{
	if (NewPreviousStaminaOnTarget > 0.f)
	{
		PreviousStaminaOnTarget = NewPreviousStaminaOnTarget;
		bHasPreviousStaminaOnTarget = true;
	}
}

void FNinjaCombatGameplayEffectContext::SetDamageApplied(const float NewDamageApplied)
{
	DamageApplied = NewDamageApplied;
	bHasDamageApplied = true;	
}

void FNinjaCombatGameplayEffectContext::SetMitigationCost(const float NewMitigationCost)
{
	MitigationCost = NewMitigationCost;
	bHasMitigationCost = true;	
}

void FNinjaCombatGameplayEffectContext::SetAbsorption(const float NewAbsorption)
{
	Absorption = NewAbsorption;
	bHasAbsorption = true;	
}

FGameplayEffectContext* FNinjaCombatGameplayEffectContext::Duplicate() const
{
	FNinjaCombatGameplayEffectContext* NewContext = new FNinjaCombatGameplayEffectContext();
	*NewContext = *this;
		
	if (GetHitResult())
	{
		// Does a deep copy of the hit result.
		NewContext->AddHitResult(*GetHitResult(), true);
	}
		
	NewContext->TargetData.Append(TargetData);
	return NewContext;
}

UScriptStruct* FNinjaCombatGameplayEffectContext::GetScriptStruct() const
{
	return StaticStruct();
}

bool FNinjaCombatGameplayEffectContext::NetSerialize(FArchive& Ar, UPackageMap* Map, bool& bOutSuccess)
{
	if (!Super::NetSerialize(Ar, Map, bOutSuccess))
	{
		bOutSuccess = false;
		return false;
	}

	uint32 RepBits = 0;
	if (Ar.IsSaving())
	{
		if (bHasPreviousHealthOnTarget)	{ RepBits |= 1 << Rep_PreviousHealthOnTarget; }
		if (bHasPreviousStaminaOnTarget) { RepBits |= 1 << Rep_PreviousStaminaOnTarget; }
		if (bHasDamageApplied) { RepBits |= 1 << Rep_DamageApplied; }
		if (bHasMitigationCost) { RepBits |= 1 << Rep_MitigationCost; }
		if (bFromNearBlast) { RepBits |= 1 << Rep_FromNearBlast; }
		if (bHasAbsorption) { RepBits |= 1 << Rep_HealthShieldAbsorption; }
	}

	Ar.SerializeBits(&RepBits, BaseRepBits);

	if (RepBits & 1 << Rep_PreviousHealthOnTarget) { Ar << PreviousHealthOnTarget; }
	if (RepBits & 1 << Rep_PreviousStaminaOnTarget) { Ar << PreviousStaminaOnTarget; }
	if (RepBits & 1 << Rep_DamageApplied) { Ar << DamageApplied; }
	if (RepBits & 1 << Rep_MitigationCost) { Ar << MitigationCost; }
	if (RepBits & 1 << Rep_HealthShieldAbsorption) { Ar << Absorption; }
	
	bFromNearBlast = (RepBits & 1 << Rep_FromNearBlast) != 0;
	
	bOutSuccess = true;
	return true;
}
