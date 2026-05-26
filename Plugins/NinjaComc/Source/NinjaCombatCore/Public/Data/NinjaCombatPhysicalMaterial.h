// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "NinjaCombatPhysicalMaterial.generated.h"

/**
 * A physical material that introduces combat-related information to objects.
 */
UCLASS()
class NINJACOMBATCORE_API UNinjaCombatPhysicalMaterial : public UPhysicalMaterial
{
	
	GENERATED_BODY()
	
public:
	
	/** 
	 * Resistance against the penetration power from a firearm or other piercing mechanisms. 
	 * 
	 * The system does not have an expectation on how you'd set this up. It may be in [0,1]
	 * range or more scalar (e.g., glass = 0.2; Steel = 8.0). Just make sure that other systems,
	 * such as the firearm's Penetration Power is set with values that match the scale.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Combat", meta = (ClampMin = 0, UIMin = 0))
	float PenetrationResistance = 1.f;
	
};
