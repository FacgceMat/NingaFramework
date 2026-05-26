// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Types/FCombatFirearmTypes.h"
#include "UObject/Object.h"
#include "NinjaCombatAim.generated.h"

class UNinjaCombatAimAssist;
class AActor;
class UNinjaCombatFirearmComponent;

/**
 * Simple aiming mechanism that always aims forward using a base socket as an anchor.    
 */
UCLASS(Const, Blueprintable, BlueprintType, EditInlineNew, DefaultToInstanced, meta = (DisplayName = "Forward Aiming"))
class NINJACOMBATFIREARM_API UNinjaCombatAim : public UObject
{
	
	GENERATED_BODY()

public:

	/**
	 * Performs an aim request and returns the result.
	 * 
	 * @param Avatar		The avatar who owns the weapon.
	 * @param Firearm		Firearm component providing weapon data and logic.
	 * @param OutResult		Result from this aiming request.
	 */
	UFUNCTION(BlueprintCallable, Category = "NBS|Combat|Aim")
	void PerformAimRequest(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& OutResult) const;
	
protected:
	
	/** Reference socket used. If set to "none" will default to actor location/rotation. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Aim")
	FName MuzzleSocketName = TEXT("sProjectile");
	
	/**
	 * Computes the aim frame before any modifiers are applied.
	 * 
	 * @param Avatar		The avatar who owns the weapon.
	 * @param Firearm		Firearm component providing weapon data and logic.
	 * @param OutSource		Computed source location.
	 * @param OutDirection	Computed aim direction.
	 */
	virtual bool ComputeAimFrame(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FVector& OutSource, FVector& OutDirection) const;
	
	/**
	 * Computes the base aim before any modifiers are applied.
	 * 
	 * @param Avatar		The avatar who owns the weapon.
	 * @param Firearm		Firearm component providing weapon data and logic.
	 * @param OutResult		Result from this aiming request.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Aim", meta = (ForceAsFunction))
	void ComputeBaseAim(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& OutResult) const;	

	/**
	 * Generates a pellet layout, which is particularly relevant for weapons like a Shotgun.
	 * 
	 * @param Avatar		The avatar who owns the weapon.
	 * @param Firearm		Firearm component providing weapon data and logic.
	 * @param InOutResult	Parameters and result from this aiming request.
	 */
	UFUNCTION(BlueprintNativeEvent, Category = "NBS|Combat|Aim", meta = (ForceAsFunction))
	void GeneratePelletLayout(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& InOutResult) const;	
	
	/**
	 * Applies accuracy, spread, aim assist, recoil, etc.
	 */
	virtual void ApplyAimModifiers(const AActor* Avatar, const UNinjaCombatFirearmComponent* Firearm, FAimRequestResult& InOutResult) const;	
	
};
