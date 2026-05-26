// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatViewModel.h"
#include "Styling/SlateBrush.h"
#include "ViewModel_StatusEffect.generated.h"

class UGameplayEffectUIData;
/**
 * Represents a single instance of a status effect.
 */
UCLASS(BlueprintType, Blueprintable, DisplayName = "Status Effect ViewModel")
class NINJACOMBATUI_API UViewModel_StatusEffect : public UNinjaCombatViewModel
{
	
	GENERATED_BODY()
	
public:
	
	/** 
	 * Initializes properties from the provided effect info.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|ViewModels|Status Effect")
	virtual void InitializeFromActiveGameplayEffect(const FActiveGameplayEffect& EffectInfo);
	
	/** 
	 * Creates an icon brush using the current icon set in the UI Data.
	 * This is a better fit to configure a binding for an Image.
	 */
	UFUNCTION(BlueprintPure, FieldNotify, Category = "NBS|Combat|ViewModels|Status Effect")
	FSlateBrush GetIconBrush() const;	

	FGameplayTag GetStatusTag() const { return StatusTag; }
	FText GetDisplayName() const { return DisplayName; }
	UTexture2D* GetIcon() const { return Icon; }	
	float GetStartTime() const { return StartTime; }
	float GetDuration() const { return Duration; }
	int32 GetStackCount() const { return StackCount; }
	
	void SetStatusTag(const FGameplayTag& NewStatusTag); 
	void SetDisplayName(const FText& NewDisplayName);
	void SetIcon(UTexture2D* NewIcon);	
	void SetStartTime(float NewStartTime);
	void SetDuration(float NewDuration);
	void SetStackCount(int32 NewStackCount);
	
protected:
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, FieldNotify, Getter, Setter, Category = "Status Effect")
	FGameplayTag StatusTag = FGameplayTag::EmptyTag;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, FieldNotify, Getter, Setter, Category = "Status Effect")
	FText DisplayName = FText();
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, FieldNotify, Getter, Setter, Category = "Status Effect")
	TObjectPtr<UTexture2D> Icon = nullptr;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, FieldNotify, Getter, Setter, Category = "Status Effect")
	float StartTime = 0.f; 
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, FieldNotify, Getter, Setter, Category = "Status Effect")
	float Duration = 0.f;
	
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, FieldNotify, Getter, Setter, Category = "Status Effect")
	int32 StackCount = 0;
	
	/** Initializes properties from the provided UI data. */
	virtual bool InitializeFromGameplayEffectUIData(const UGameplayEffectUIData* Data);
	
};
