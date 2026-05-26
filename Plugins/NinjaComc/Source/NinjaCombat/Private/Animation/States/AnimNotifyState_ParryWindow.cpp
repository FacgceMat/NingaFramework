// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/States/AnimNotifyState_ParryWindow.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemGlobals.h"
#include "NinjaCombatTags.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

UAnimNotifyState_ParryWindow::UAnimNotifyState_ParryWindow()
{
	ParryWindowGameplayCueTag = Tag_GameplayCue_Combat_Parry_Window;
}

void UAnimNotifyState_ParryWindow::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(MeshComp->GetOwner());
	if (IsValid(AbilitySystemComponent) && !AbilitySystemComponent->HasMatchingGameplayTag(Tag_Combat_State_Parry_Victim))
	{
		// Adding a loose gameplay tag is enough to trigger a replication in the combat manager.
		AbilitySystemComponent->AddLooseGameplayTag(Tag_Combat_State_Parry_Victim);
		bAddedTag = true;

		if (ParryWindowGameplayCueTag.IsValid())
		{
			AbilitySystemComponent->ExecuteGameplayCue(ParryWindowGameplayCueTag);
		}
	}
}

void UAnimNotifyState_ParryWindow::HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	Super::HandleTimeExpired(MeshComp, Animation);
	
	if (!bAddedTag)
	{
		return;		
	}
	
	UAbilitySystemComponent* AbilitySystemComponent = UAbilitySystemGlobals::GetAbilitySystemComponentFromActor(MeshComp->GetOwner());
	if (IsValid(AbilitySystemComponent))
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(Tag_Combat_State_Parry_Victim);	
	}		
}

FString UAnimNotifyState_ParryWindow::GetNotifyName_Implementation() const
{
	static FString NotifyName = TEXT("Parry Window");  
	return NotifyName;
}
