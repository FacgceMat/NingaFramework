// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/Providers/Animation/AnimationProvider_HitReaction.h"

#include "Chooser.h"
#include "ChooserFunctionLibrary.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "AbilitySystem/NinjaCombatGameplayAbility.h"
#include "Animation/AnimMontage.h"
#include "Engine/World.h"
#include "Interfaces/Animation/CombatAnimationContextProviderInterface.h"

UAnimMontage* UAnimationProvider_HitReaction::GetMontageToPlay_Implementation(UNinjaCombatGameplayAbility* CombatAbility) const
{
	UAnimMontage* AnimMontage = GetAbilityAnimationMontage(CombatAbility);
	if (AnimMontage != nullptr)
	{
		// The ability is overriding the value.
		return AnimMontage;
	}

	if (AnimationSource == EHitReactionAnimationSource::AnimationContext && HitReactionContexts.Num() > 0)
	{
		UAnimMontage* Montage = SelectAnimationFromContext(CombatAbility);
		if (IsValid(Montage))
		{
			return Montage;
		}
	}
	else if (AnimationSource == EHitReactionAnimationSource::ChooserTable && IsValid(AnimationChooserTable))
	{
		TOptional<FHitReactionAnimationParameters> ParametersOp = CreateHitReactionEvaluationParameters(CombatAbility);
		if (ParametersOp.IsSet())
		{
			FChooserEvaluationContext EvaluationContext;
			EvaluationContext.AddStructParam<FHitReactionAnimationParameters>(ParametersOp.GetValue());
			
			const FInstancedStruct InstancedChooser = UChooserFunctionLibrary::MakeEvaluateChooser(AnimationChooserTable);
			UObject* Result = UChooserFunctionLibrary::EvaluateObjectChooserBase(EvaluationContext, InstancedChooser, UAnimMontage::StaticClass());

			if (Result && Result->IsA<UAnimMontage>())
			{
				return Cast<UAnimMontage>(Result);
			}
		}
	}

	// Did not manage to get an animation, return the default one.
	return DefaultAnimationMontage;
}

bool UAnimationProvider_HitReaction::GetAnimationContext(const UNinjaCombatGameplayAbility* CombatAbility, FGameplayTagContainer& OutContext)
{
	if (IsValid(CombatAbility) && CombatAbility->Implements<UCombatAnimationContextProviderInterface>())
	{
		return ICombatAnimationContextProviderInterface::Execute_GetAnimationContext(CombatAbility, OutContext);
	}

	return false;
}

bool UAnimationProvider_HitReaction::GetEffectContext(const UNinjaCombatGameplayAbility* CombatAbility, FGameplayEffectContextHandle& OutHandle)
{
	if (IsValid(CombatAbility) && CombatAbility->Implements<UCombatAnimationContextProviderInterface>())
	{
		return ICombatAnimationContextProviderInterface::Execute_GetEffectContext(CombatAbility, OutHandle);
	}

	return false;	
}

bool UAnimationProvider_HitReaction::GetLastMagnitude(const UNinjaCombatGameplayAbility* CombatAbility, float& OutMagnitude)
{
	if (IsValid(CombatAbility) && CombatAbility->Implements<UCombatAnimationContextProviderInterface>())
	{
		OutMagnitude = ICombatAnimationContextProviderInterface::Execute_GetLastEventMagnitude(CombatAbility);
		return true;
	}

	return false;		
}

UAnimMontage* UAnimationProvider_HitReaction::SelectAnimationFromContext(const UNinjaCombatGameplayAbility* CombatAbility) const
{
	if (IsValid(CombatAbility) && CombatAbility->Implements<UCombatAnimationContextProviderInterface>())
	{
		FGameplayTagContainer Context;
		if (GetAnimationContext(CombatAbility, Context))
		{
			for (const FHitReactionContext& HitReactionContext : HitReactionContexts)
			{
				if (Applies(Context, HitReactionContext))
				{
					return HitReactionContext.AnimMontage;
				}
			}	
		}
	}

	return nullptr;
}

TOptional<FHitReactionAnimationParameters> UAnimationProvider_HitReaction::CreateHitReactionEvaluationParameters(const UNinjaCombatGameplayAbility* CombatAbility) const
{
	float HitAngle;
	float Magnitude;
	FGameplayTagContainer Context;
	
	if (IsValid(CombatAbility)
		&& CalculateAnimationAngle(CombatAbility, HitAngle)
		&& GetLastMagnitude(CombatAbility, Magnitude)
		&& GetAnimationContext(CombatAbility, Context))
	{
		FHitReactionAnimationParameters Parameters;
		Parameters.HitStrength = Magnitude;
		Parameters.HitAngle = HitAngle;
		Parameters.ContextTags.AppendTags(Context);
		return Parameters;
	}
	
	return TOptional<FHitReactionAnimationParameters>();
}

bool UAnimationProvider_HitReaction::CalculateAnimationAngle_Implementation(const UNinjaCombatGameplayAbility* CombatAbility, float& OutAngle) const
{
	FGameplayEffectContextHandle Handle;
	if (!GetEffectContext(CombatAbility, Handle))
	{
		OutAngle = 0.f;
		return false;
	}

	const AActor* Instigator = Handle.GetInstigator();
	if (!IsValid(Instigator))
	{
		OutAngle = 0.f;
		return false;
	}
	
	const FHitResult* HitResult = Handle.GetHitResult();
	if (HitResult == nullptr)
	{
		OutAngle = 0.f;
		return false;
	}
	
	const AActor* Avatar = CombatAbility->GetAvatarActorFromActorInfo();
	if (Avatar == nullptr)
	{
		OutAngle = 0.f;
		return false;
	}
	
	static constexpr float FrontAngle = 0.f;
	OutAngle = UNinjaCombatFunctionLibrary::CalculateHitAngleFromHitResult(Instigator, Avatar, *HitResult, FrontAngle, HitLocationWeight, AttackerLocationWeight);
	
	COMBAT_LOG_ARGS(Verbose, "Hit Direction is %f.", OutAngle);
	return true;
}

bool UAnimationProvider_HitReaction::Applies_Implementation(const FGameplayTagContainer& AbilityContext, const FHitReactionContext& HitReactionContext) const
{
	return HitReactionContext.ContextTags.HasAnyExact(AbilityContext)
		&& IsValid(HitReactionContext.AnimMontage);
}

#if WITH_EDITOR
void UAnimationProvider_HitReaction::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);

	const FName PropertyName = PropertyChangedEvent.GetPropertyName();
	if (PropertyName == GET_MEMBER_NAME_CHECKED(ThisClass, AnimationSource))
	{
		bUseContextDirections = (AnimationSource == EHitReactionAnimationSource::AnimationContext);
	}
}
#endif