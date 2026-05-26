// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/States/AnimNotifyState_TrackMotionWarpTarget.h"

#include "NinjaCombatFunctionLibrary.h"
#include "Animation/AnimMontage.h"
#include "Components/NinjaCombatMotionWarpingComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Types/FCombatWarpContext.h"

void UAnimNotifyState_TrackMotionWarpTarget::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	UActorComponent* MotionWarping = UNinjaCombatFunctionLibrary::GetMotionWarpingComponent(MeshComp->GetOwner());
	if (IsValid(MotionWarping))
	{
		FCombatWarpContext_TargetingPreset WarpContext;
		WarpContext.WarpTargetingPreset = MotionWarpingTargetPreset;
		WarpContext.bTrackTarget = true;
		WarpContext.bTrackContinuously = bTrackContinuously;

		const FInstancedStruct InstancedStruct = FInstancedStruct::Make(WarpContext);
		ICombatMotionWarpingInterface::Execute_SetCombatWarpTarget(MotionWarping, WarpName, InstancedStruct);
	}
}

void UAnimNotifyState_TrackMotionWarpTarget::HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	Super::HandleTimeExpired(MeshComp, Animation);

	UActorComponent* MotionWarping = UNinjaCombatFunctionLibrary::GetMotionWarpingComponent(MeshComp->GetOwner());
	if (IsValid(MotionWarping))
	{
		ICombatMotionWarpingInterface::Execute_StopTrackingWarpTarget(MotionWarping, WarpName);
	}	
}

FString UAnimNotifyState_TrackMotionWarpTarget::GetNotifyName_Implementation() const
{
	return TEXT("Track Motion Warp Target");  
}