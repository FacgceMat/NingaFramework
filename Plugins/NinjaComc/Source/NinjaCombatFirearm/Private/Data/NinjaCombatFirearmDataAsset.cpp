// Ninja Bear Studio Inc., all rights reserved.
#include "Data/NinjaCombatFirearmDataAsset.h"

#include "GameplayEffect.h"
#include "AbilitySystem/Effects/CombatEffect_FirearmDamage.h"
#include "Engine/DataTable.h"
#include "Engine/EngineTypes.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

const FPrimaryAssetType	UNinjaCombatFirearmDataAsset::DataAssetType = COMBAT_FIREARM_DATA_ASSET_NAME;

FPrimaryAssetId UNinjaCombatFirearmDataAsset::GetPrimaryAssetId() const
{
	return FPrimaryAssetId(DataAssetType, GetFName());
}

UNinjaCombatFirearmDataAsset::UNinjaCombatFirearmDataAsset()
{
	DamageEffectClass = UCombatEffect_FirearmDamage::StaticClass();	
}

#if WITH_EDITOR
bool UNinjaCombatFirearmDataAsset::CanEditChange(const FProperty* InProperty) const
{
	const FName DefaultRowPropName = GET_MEMBER_NAME_CHECKED(ThisClass, DefaultRowName);
	if (DefaultRowPropName == InProperty->GetName())
	{
		return IsValid(ImpactTable);
	}

	return Super::CanEditChange(InProperty);
}

void UNinjaCombatFirearmDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ThisClass, AmmoLimit) || PropertyName == GET_MEMBER_NAME_CHECKED(ThisClass, InitialAmmo))
	{
		if (InitialAmmo < 0) { InitialAmmo = 0; }
		if (AmmoLimit < 0) { AmmoLimit = 0; }
		InitialAmmo = FMath::Min(InitialAmmo, AmmoLimit);
	}
	
	Super::PostEditChangeProperty(PropertyChangedEvent);
}

EDataValidationResult UNinjaCombatFirearmDataAsset::IsDataValid(FDataValidationContext& Context) const
{
	const EDataValidationResult Overall = Super::IsDataValid(Context);
	bool bHasErrors = false;
	
	if (FireRate <= 0.f)
	{
		Context.AddError(NSLOCTEXT("CombatFirearmValidation", "InvalidFireRate", "FireRate must be greater than zero."));
		bHasErrors = true;
	}
	
	if (Precision < 0.f || Precision > 1.f)
	{
		Context.AddError(NSLOCTEXT("CombatFirearmValidation", "InvalidPrecision", "Precision must be in the [0, 1] range."));
		bHasErrors = true;
	}
	
	if (SpreadFactor > MaxSpreadFactor)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("SpreadFactor"), FText::FromString(FString::Printf(TEXT("%f"), SpreadFactor)));
		Args.Add(TEXT("MaxSpreadFactor"), FText::FromString(FString::Printf(TEXT("%f"), MaxSpreadFactor)));
		
		const FText Message = FText::Format(NSLOCTEXT("CombatFirearmValidation", "InvalidMaxSpread", "MaxSpreadFactor {MaxSpreadFactor} must be greater than or equal to SpreadFactor {SpreadFactor}."), Args);
		Context.AddError(Message);
		bHasErrors = true;
	}
	
	if (SpreadFactor > 0.f && MaxSpreadFactor == 0.f)
	{
		Context.AddWarning(NSLOCTEXT("CombatFirearmValidation", "ZeroMaxSpread", "SpreadFactor is greater than zero but MaxSpreadFactor is zero. Precision will degrade instantly."));
	}	
	
	if (PelletsPerShot == 1 && SpreadAngle > 0.f)
	{
		Context.AddWarning(NSLOCTEXT("CombatFirearmValidation", "UnusedSpreadAngle", "SpreadAngle is set but PelletsPerShot is 1. This value will have no effect."));
	}
	
	if (FireMode == EShootAbilityFireMode::Burst && BurstSize <= 0)
	{
		Context.AddError(NSLOCTEXT("CombatFirearmValidation", "InvalidBurstSize", "BurstSize must be greater than zero when FireMode is set to Burst."));
		bHasErrors = true;
	}	
	
	if (Implementation == EShootAbilityImplementation::Projectile && !ProjectileClass)
	{
		Context.AddError(NSLOCTEXT("CombatFirearmValidation", "MissingProjectileClass", "ProjectileClass must be set when Implementation is Projectile."));
		bHasErrors = true;
	}
	
	if (EffectiveDistance <= 0.f)
	{
		Context.AddWarning(NSLOCTEXT("CombatFirearmValidation", "ZeroEffectiveDistance", "EffectiveDistance is zero or negative. The firearm will not be able to hit targets."));
	}
	
	if (InitialAmmo > AmmoLimit)
	{
		Context.AddWarning(NSLOCTEXT("CombatFirearmValidation", "TooMuchInitialAmmo", "Initial ammo should not be greater than ammo limit, it will be capped."));
	}
	
	if (InitialAmmo < 0)
	{
		Context.AddError(NSLOCTEXT("CombatFirearmValidation", "InvalidInitialAmmo", "Initial ammo must be greater than zero."));
	}
	
	if (AmmoLimit < 0)
	{
		Context.AddError(NSLOCTEXT("CombatFirearmValidation", "InvalidAmmoLimit", "Ammo limit must be greater than zero."));
	}	
	
	if (!DamageEffectClass)
	{
		Context.AddWarning(NSLOCTEXT("CombatFirearmValidation", "MissingDamageEffect", "DamageEffectClass is not set. This firearm will not apply damage unless handled elsewhere."));
	}	
	
	const EDataValidationResult Assessment = bHasErrors ? EDataValidationResult::Invalid : EDataValidationResult::Valid;
	return CombineDataValidationResults(Assessment, Overall);	
}
#endif