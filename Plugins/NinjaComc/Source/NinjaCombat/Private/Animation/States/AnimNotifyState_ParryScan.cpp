// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/States/AnimNotifyState_ParryScan.h"

#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/ActorComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Interfaces/CombatParryScanWindowModifierInterface.h"

UAnimNotifyState_ParryScan::UAnimNotifyState_ParryScan()
{
	MeleeScanTags.RemoveTag(Tag_Combat_State_Parry_Victim);
	MeleeScanTags.AddTagFast(Tag_Combat_State_Parry_Attacker);
	
	ParryWindowTag = FGameplayTag::EmptyTag;
}

bool UAnimNotifyState_ParryScan::CanExecuteScan()
{
	if (!Super::CanExecuteScan())
	{
		return false;
	}

	if (!IsValid(ScanMeshComponent))
	{
		return false;
	}

	const AActor* Owner = ScanMeshComponent->GetOwner();
	checkf(IsValid(Owner), TEXT("Sanity Check: Owner should be valid!"));
	
	if (ParryWindowTag.IsValid())
	{
		if (!Owner->Implements<UCombatParryScanWindowModifierInterface>())
		{
			return false;	
		}

		if (!ICombatParryScanWindowModifierInterface::Execute_IsParryWindowActive(Owner, ParryWindowTag))
		{
			return false;
		}	
	}

	return true;
}

void UAnimNotifyState_ParryScan::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);

	if (!IsValid(ScanMeshComponent))
	{
		return;
	}

	float ParryDuration = TotalDuration;

	const AActor* ParryOwner = ScanMeshComponent->GetOwner();
	if (IsValid(ParryOwner) && ParryOwner->Implements<UCombatParryScanWindowModifierInterface>())
	{
		const float ExternalDuration = ICombatParryScanWindowModifierInterface::Execute_GetParryScanWindowLength(ParryOwner, ParryWindowTag);
		if (ExternalDuration > 0.f)
		{
			ParryDuration = ExternalDuration;
		}
	}

	// Play rate is set by the call to "super".
	EffectiveDuration = ParryDuration / PlayRate;
}

void UAnimNotifyState_ParryScan::HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	Super::HandleTimeExpired(MeshComp, Animation);
	EndMeleeScan(MeshComp);
}

FString UAnimNotifyState_ParryScan::GetNotifyName_Implementation() const
{
	if (!ParryWindowTag.IsValid())
	{
		return TEXT("Parry Scan");
	}
	
	// Get the full gameplay tag string.
	const FString TagString = ParryWindowTag.ToString();
	
	// Extract the last segment after the last dot.
	FString ExtractedValue;
	if (TagString.Split(TEXT("."), nullptr, &ExtractedValue, ESearchCase::IgnoreCase, ESearchDir::FromEnd))
	{
		return FString::Printf(TEXT("Parry Scan (%s)"), *ExtractedValue);
	}

	// Fallback if no dot was found (shouldn't happen).
	return FString::Printf(TEXT("Parry Scan (%s)"), *TagString);
}

