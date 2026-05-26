// Ninja Bear Studio Inc., all rights reserved.
#include "UI/ViewModel/ViewModel_StatusEffect.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayEffect.h"
#include "AbilitySystem/Effects/Components/GameplayEffectUIData_CombatStatus.h"
#include "Engine/Texture2D.h"

void UViewModel_StatusEffect::InitializeFromActiveGameplayEffect(const FActiveGameplayEffect& EffectInfo)
{
	if (!IsValid(EffectInfo.Spec.Def))
	{
		return;
	}
	
	const TSubclassOf<UGameplayEffect> EffectClass = EffectInfo.Spec.Def->GetClass();
	const UGameplayEffectUIData* Data = UAbilitySystemBlueprintLibrary::GetGameplayEffectUIData(EffectClass, UGameplayEffectUIData::StaticClass());
	
	if (InitializeFromGameplayEffectUIData(Data))
	{
		SetStartTime(EffectInfo.StartWorldTime);
		SetStackCount(EffectInfo.ClientCachedStackCount);
		
		const float NewDuration = FMath::Max(EffectInfo.GetDuration(), 0.f);
		SetDuration(NewDuration);
	}
}

bool UViewModel_StatusEffect::InitializeFromGameplayEffectUIData(const UGameplayEffectUIData* Data)
{
	const UGameplayEffectUIData_CombatStatus* CombatData = Cast<UGameplayEffectUIData_CombatStatus>(Data);
	if (!IsValid(CombatData))
	{
		return false;
	}
	
	SetStatusTag(CombatData->StatusTag);
	SetDisplayName(CombatData->DisplayName);
	SetIcon(CombatData->Icon);
	
	return true;
}

FSlateBrush UViewModel_StatusEffect::GetIconBrush() const
{
	FSlateBrush Brush;
	
	if (IsValid(Icon))
	{
		Brush.SetResourceObject(Icon);
		Brush.DrawAs = ESlateBrushDrawType::Image;
		Brush.ImageSize = FVector2D(Icon->GetSizeX(), Icon->GetSizeY());
	}
	
	return Brush;	
}

void UViewModel_StatusEffect::SetStatusTag(const FGameplayTag& NewStatusTag)
{
	UE_MVVM_SET_PROPERTY_VALUE(StatusTag, NewStatusTag);
}

void UViewModel_StatusEffect::SetDisplayName(const FText& NewDisplayName)
{
	UE_MVVM_SET_PROPERTY_VALUE(DisplayName, NewDisplayName);
}

void UViewModel_StatusEffect::SetIcon(UTexture2D* NewIcon)
{
	if (UE_MVVM_SET_PROPERTY_VALUE(Icon, NewIcon))
	{
		UE_MVVM_BROADCAST_FIELD_VALUE_CHANGED(GetIconBrush);
	}	
}

void UViewModel_StatusEffect::SetStartTime(const float NewStartTime)
{
	UE_MVVM_SET_PROPERTY_VALUE(StartTime, NewStartTime);
}

void UViewModel_StatusEffect::SetDuration(const float NewDuration)
{
	UE_MVVM_SET_PROPERTY_VALUE(Duration, NewDuration);
}

void UViewModel_StatusEffect::SetStackCount(const int32 NewStackCount)
{
	UE_MVVM_SET_PROPERTY_VALUE(StackCount, NewStackCount);
}
