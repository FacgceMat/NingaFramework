// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "NinjaCombatViewModel.h"
#include "ViewModel_Firearm.generated.h"

class UActorComponent;
class UNinjaCombatFirearmComponent;

/**
 * Exposes firearm-related data.
 */
UCLASS(BlueprintType, Blueprintable, DisplayName = "Firearm ViewModel")
class NINJACOMBATUI_API UViewModel_Firearm : public UNinjaCombatViewModel
{
	
	GENERATED_BODY()
	
public:
	
	/** 
	 * Binds the viewmodel to a firearm actor. The actor must have a Firearm Component.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|ViewModels|Firearm")
	void BindToFirearmActor(AActor* WeaponActor);
	
	/** 
	 * Binds the viewmodel to a firearm component.
	 */
	UFUNCTION(BlueprintCallable, BlueprintCosmetic, Category = "NBS|Combat|ViewModels|Firearm")
	void BindToFirearmComponent(UNinjaCombatFirearmComponent* FirearmComponent);

	virtual void BindToCombatSystem(AActor* CombatActor);
	virtual void UnbindFromCombatSystem(AActor* CombatActor);
	virtual void BeginDestroy() override;
	
	bool HasFirearm() const { return bHasFirearm; }
	int32 GetCurrentAmmo() const { return CurrentAmmo; }
	int32 GetAmmoLimit() const { return AmmoLimit; }
	int32 GetTotalAvailableAmmo() const { return TotalAvailableAmmo; }
	float GetAmmoPercent() const { return AmmoPercent; }
	
	void SetHasFirearm(bool bNewValue);
	void SetCurrentAmmo(int32 NewValue);
	void SetAmmoLimit(int32 NewValue);
	void SetTotalAvailableAmmo(int32 NewValue);
	void SetAmmoPercent(float NewValue);
	
protected:
	
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Firearm", Getter = "HasFirearm", Setter = "SetHasFirearm")
	bool bHasFirearm = false;
	
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Firearm", Getter, Setter)
	int32 CurrentAmmo = 0;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Firearm", Getter, Setter)
	int32 AmmoLimit = 0;

	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Firearm", Getter, Setter)
	int32 TotalAvailableAmmo = 0;
	
	UPROPERTY(BlueprintReadOnly, FieldNotify, Category = "Firearm", Getter, Setter)
	float AmmoPercent = 0.f;
	
	void RefreshAmmo();
	void UnbindFromFirearm();
	
	void TrySetTotalAvailableAmmo();
	
	UFUNCTION()
	void HandleAmmoChanged(FGameplayTagContainer AmmoTags, int32 AmmoCount);
	
private:

	FDelegateHandle AmmoChangedHandle;
	
	UPROPERTY()
	TObjectPtr<UActorComponent> AmmoStorage;
	
	UPROPERTY()
	TObjectPtr<UNinjaCombatFirearmComponent> Firearm;
	
};
