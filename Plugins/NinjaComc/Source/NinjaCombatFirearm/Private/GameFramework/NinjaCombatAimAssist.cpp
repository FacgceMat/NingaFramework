// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatAimAssist.h"

bool UNinjaCombatAimAssist::ResolveAimAssist_Implementation(const AActor* Avatar,
	const UNinjaCombatFirearmComponent* Firearm, const FCombatFirearmAimIntent& AimIntent, const FVector& AimOrigin,
	const FVector& RawAimDirection, FVector& ModifiedAimDirection) const
{
	return false;
}
