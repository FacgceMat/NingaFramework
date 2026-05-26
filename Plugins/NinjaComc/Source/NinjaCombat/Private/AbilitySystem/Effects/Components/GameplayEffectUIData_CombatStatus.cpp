// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Effects/Components/GameplayEffectUIData_CombatStatus.h"

UGameplayEffectUIData_CombatStatus::UGameplayEffectUIData_CombatStatus()
{
	StatusTag = FGameplayTag::EmptyTag;
	DisplayName = NSLOCTEXT("CombatStatusData", "SampleName", "Status Name");
}
