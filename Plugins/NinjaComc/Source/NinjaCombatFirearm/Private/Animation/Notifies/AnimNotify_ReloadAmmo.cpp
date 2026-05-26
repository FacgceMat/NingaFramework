// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/Notifies/AnimNotify_ReloadAmmo.h"

#include "NinjaCombatFirearmTags.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/NinjaCombatAnimNotifyHelpers.h"

UAnimNotify_ReloadAmmo::UAnimNotify_ReloadAmmo()
{
	bEnableExternalScheduling = true;
}

void UAnimNotify_ReloadAmmo::OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context)
{
	const AActor* Owner = Context.Avatar;
	if (!IsValid(Owner))
	{
		return;
	}
	
	FNinjaCombatAnimNotifyHelpers::BroadcastEvent(Owner, Tag_Combat_Event_Reload);
}

FString UAnimNotify_ReloadAmmo::GetNotifyName_Implementation() const
{
	return TEXT("Reload Ammo");
}
