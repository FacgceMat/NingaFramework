// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/Notifies/AnimNotify_Cast.h"

#include "NinjaCombatTags.h"
#include "Animation/AnimMontage.h"
#include "Animation/NinjaCombatAnimNotifyHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/NinjaCombatCastRequest.h"
#include "GameFramework/Pawn.h"

UAnimNotify_Cast::UAnimNotify_Cast()
{
	bEnableExternalScheduling = true;
}

void UAnimNotify_Cast::OnScheduledBegin_Implementation(const FCombatAnimationScheduleContext& Context)
{
	AActor* CastOwner = Context.Avatar;
	APawn* Instigator = Cast<APawn>(CastOwner);
	
	const UNinjaCombatCastRequest* CastRequest = UNinjaCombatCastRequest::NewInstance(UNinjaCombatCastRequest::StaticClass(), this, CastOwner, Instigator, nullptr);
	FNinjaCombatAnimNotifyHelpers::BroadcastEvent(CastOwner, Tag_Combat_Event_Cast, CastRequest);
}

FString UAnimNotify_Cast::GetNotifyName_Implementation() const
{
	return "Cast Spell";
}
