// Ninja Bear Studio Inc., all rights reserved.
#include "Targeting/TargetingFilterTask_TargetLock.h"

#include "NinjaCombatFunctionLibrary.h"
#include "Interfaces/Components/CombatTargetManagerInterface.h"

bool UTargetingFilterTask_TargetLock::ShouldFilterTarget(const FTargetingRequestHandle& TargetingHandle, const FTargetingDefaultResultData& TargetData) const
{
	const FTargetingSourceContext* SourceContext = FTargetingSourceContext::Find(TargetingHandle);
	if (!SourceContext)
	{
		// No context. Odd and most likely never going to happen.
		return false;
	}
	
	const AActor* SourceActor = SourceContext->SourceActor;
	const AActor* TargetActor = TargetData.HitResult.GetActor();

	const UActorComponent* TargetManager = UNinjaCombatFunctionLibrary::GetTargetManagerComponent(TargetActor);
	if (!UNinjaCombatFunctionLibrary::IsValidTargetManagerComponent(TargetManager))
	{
		// No target manager component. Do not filter out this target.
		return false;
	}

	const AActor* CurrentTarget = ICombatTargetManagerInterface::Execute_GetCombatTarget(TargetManager);
	if (CurrentTarget == nullptr)
	{
		// No current target. Do not filter out this target.
		return false;
	}

	const bool bLockedOnSource = SourceActor == CurrentTarget; 
	return (!bLockedOnSource) ^ bInvert;
}
