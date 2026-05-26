// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "Engine/World.h"
#include "FCombatFirearmAimIntent.generated.h"

UENUM(BlueprintType)
enum class EFirearmAimMode : uint8
{
	Gamepad,
	Mouse
};

/** Stores base info for the player's aim intent. */
USTRUCT(BlueprintType)
struct FCombatFirearmAimIntent
{
	
	GENERATED_BODY()

	/** True if this aim intent has been explicitly set and should override weapon aim. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Intent")
	bool bHasValidAim = false;
	
	/** Defines how this intent was captured. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Intent")
	EFirearmAimMode AimMode = EFirearmAimMode::Mouse;	
	
	/** Desired rotation either from the character (mouse) or imput direction (gamepad). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Intent")
	FVector_NetQuantizeNormal AimDirection;

	/** Position in the world where the mouse was when the intent was registered. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Intent")
	FVector_NetQuantize CursorWorldPoint;

	/** Time on the client when this intent was registered. Can be used by the server to do rewind assists. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Aim Intent")
	float ClientTimeSeconds = 0.f;
	
	static FCombatFirearmAimIntent CreateGamepadAimIntent(const UObject* Source, const FVector& AimDirection)
	{
		FCombatFirearmAimIntent Intent;
		Intent.bHasValidAim = true;
		Intent.AimMode = EFirearmAimMode::Gamepad;
		Intent.AimDirection = AimDirection.GetSafeNormal();
		Intent.CursorWorldPoint = FVector::ZeroVector;
		Intent.ClientTimeSeconds = IsValid(Source) ? Source->GetWorld()->GetTimeSeconds() : 0.f;
		return Intent; 
	}
	
	static FCombatFirearmAimIntent CreateMouseAimIntent(const UObject* Source, const FVector& AimDirection, const FVector& CursorWorldPoint)
	{
		FCombatFirearmAimIntent Intent;
		Intent.bHasValidAim = true;
		Intent.AimMode = EFirearmAimMode::Mouse;
		Intent.AimDirection = AimDirection.GetSafeNormal();
		Intent.CursorWorldPoint = CursorWorldPoint;
		Intent.ClientTimeSeconds = IsValid(Source) ? Source->GetWorld()->GetTimeSeconds() : 0.f;
		return Intent; 
	}	
};
