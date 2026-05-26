// Ninja Bear Studio Inc., all rights reserved.
#include "Animation/States/AnimNotifyState_MeleeScan.h"

#include "AbilitySystemComponent.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatSettings.h"
#include "NinjaCombatTags.h"
#include "Animation/AnimMontage.h"
#include "Animation/NinjaCombatAnimNotifyHelpers.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatManagerComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/NinjaCombatMeleeScan.h"

#if WITH_EDITOR
#include "Misc/DataValidation.h"
#endif

UAnimNotifyState_MeleeScan::UAnimNotifyState_MeleeScan()
{
	bHasStarted = false;
	bHasEnded = false;
	RequestId = INDEX_NONE;
	
	Source = ECombatAbilitySource::Weapon;
	WeaponQuery = FGameplayTagQuery::EmptyQuery;
	MeleeScanClass = GetDefault<UNinjaCombatSettings>()->MeleeScanClass;
	
	bUsesComponentTag = false;
	ComponentTag = FGameplayTag::EmptyTag;
	
	ScanSocketPrefix = TEXT("sScan");
	ScanChannels.Append(GetDefault<UNinjaCombatSettings>()->MeleeScanChannels);
	ScanMode = EMeleeScanMode::LineTrace;
	
	SphereRadius = 20.f;
	BoxHalfExtent = FVector::OneVector;
	CapsuleExtent = FVector::OneVector;

	MeleeScanTags = FGameplayTagContainer(Tag_Combat_State_Parry_Victim);
	MeleeScanGameplayCueTag = Tag_GameplayCue_Combat_MeleeTrails;
}

bool UAnimNotifyState_MeleeScan::CanExecuteScan()
{
	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		return IsValid(OverlapComponent);
	}

	if (ScanMode != EMeleeScanMode::ComponentOverlap)
	{
		return IsValid(ScanMeshComponent) && !ScanSocketNames.IsEmpty();
	}
	
	return true;
}

void UAnimNotifyState_MeleeScan::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation, const float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	Super::NotifyBegin(MeshComp, Animation, TotalDuration, EventReference);
	
	AActor* Owner = MeshComp->GetOwner();
	if (!IsValid(Owner))
	{
		return;
	}

	UNinjaCombatManagerComponent* CombatManager = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(Owner);
	if (!IsValid(CombatManager))
	{
		return;
	}
	
	AActor* SourceObject;
	if (Source == ECombatAbilitySource::Owner)
	{
		SourceObject = Owner;
	}
	else
	{
		SourceObject = TryFindSelectedWeapon(Owner);
	}
	
	AActor* Causer;
	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		InitializeForComponentOverlap(SourceObject);
		Causer = IsValid(OverlapComponent) ? OverlapComponent->GetOwner() : nullptr;
	}
	else
	{
		InitializeForLineTraceOrSweep(SourceObject);	
		Causer = IsValid(ScanMeshComponent) ? ScanMeshComponent->GetOwner() : nullptr;
	}

	if (IsValid(SourceObject) && IsValid(Causer))
	{
		// Fully initialized. This test can execute with a full context.
		if (!CanExecuteScan())
		{
			UE_LOG(LogNinjaCombatMeleeScan, Verbose, TEXT("Melee Scan cancelled by execution override."));
			return;	
		}
		
		const UNinjaCombatMeleeScan* MeleeScan = CreateMeleeScanInstance(Owner, Causer, TotalDuration);
		if (!IsValid(MeleeScan))
		{
			UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Melee Scan creation failed, scan will not start."));
			return;
		}
		
		RequestId = CombatManager->RegisterMeleeScanRequest(MeleeScan);
		bHasStarted = true;
	}
}

void UAnimNotifyState_MeleeScan::InitializeForLineTraceOrSweep(const AActor* AssetSource)
{
	if (!IsValid(AssetSource))
	{
		return;
	}
	
	// First, use the interface as it may provide fast access to the component.
	if (AssetSource->Implements<UCombatMeleeInterface>())
	{
		if (bUsesComponentTag && ComponentTag.IsValid())
		{
			ScanMeshComponent = ICombatMeleeInterface::Execute_GetMeleeMeshByTag(AssetSource, ComponentTag);
		}
		else
		{
			ScanMeshComponent = ICombatMeleeInterface::Execute_GetMeleeMesh(AssetSource);
		}
	}

	// As a fallback, try to find the component tagged with the melee scan source tag.
	if (ScanMeshComponent == nullptr)
	{
		const FName Tag = Tag_Combat_Component_MeleeScanSource.GetTag().GetTagName();
		ScanMeshComponent = AssetSource->FindComponentByTag<UMeshComponent>(Tag);	
	}

	// Retrieve the sockets from the mesh.
	if (IsValid(ScanMeshComponent))
	{
		const FString SocketPrefixString = ScanSocketPrefix.ToString();
		const TArray<FName>& AllSockets = ScanMeshComponent->GetAllSocketNames();

		ScanSocketNames = AllSockets.FilterByPredicate([SocketPrefixString](const FName& SocketName)
		{
			const FString SocketString = SocketName.ToString();
			return SocketString.StartsWith(SocketPrefixString);
		});
	}
}

void UAnimNotifyState_MeleeScan::InitializeForComponentOverlap(const AActor* AssetSource)
{
	if (!IsValid(AssetSource))
	{
		return;
	}
	
	// First, use the interface as it may provide fast access to the component.
	if (AssetSource->Implements<UCombatMeleeInterface>())
	{
		if (bUsesComponentTag && ComponentTag.IsValid())
		{
			OverlapComponent = ICombatMeleeInterface::Execute_GetMeleeOverlapByTag(AssetSource, ComponentTag);
		}
		else
		{
			OverlapComponent = ICombatMeleeInterface::Execute_GetMeleeOverlap(AssetSource);
		}
	}
	
	// As a fallback, try to find the component tagged with the melee scan overlap tag.
	if (OverlapComponent == nullptr)
	{
		const FName Tag = Tag_Combat_Component_MeleeScanOverlap.GetTag().GetTagName();
		OverlapComponent = AssetSource->FindComponentByTag<UShapeComponent>(Tag);	
	}
}

AActor* UAnimNotifyState_MeleeScan::TryFindSelectedWeapon(const AActor* Owner)
{
	AActor* Weapon = FNinjaCombatAnimNotifyHelpers::GetWeapon(Owner, WeaponQuery);
	if (!IsValid(Weapon))
	{
#if !WITH_EDITOR
		// Only log this warning in the game. No point doing it in the animation editor.
		UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Weapon Query %s did not return a valid weapon!"), *WeaponQuery.GetDescription());
#endif		
	}
	
	return Weapon;
}

UNinjaCombatMeleeScan* UAnimNotifyState_MeleeScan::CreateMeleeScanInstance_Implementation(AActor* Owner, AActor* Causer, const float Duration) const
{
	UNinjaCombatMeleeScan* MeleeScan = nullptr;
	
	TSubclassOf<UNinjaCombatMeleeScan> ScanClass = MeleeScanClass; 
	if (!IsValid(ScanClass))
	{
		// Use the default class since an actual scan class was not provided.
		ScanClass = UNinjaCombatMeleeScan::StaticClass();
	}
	
	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		MeleeScan = UNinjaCombatMeleeScan::NewComponentOverlapInstance(
			ScanClass, Owner, Owner, Causer, OverlapComponent,Duration);
		
		UE_LOG(LogNinjaCombatMeleeScan, Verbose, TEXT("Created Melee Scan '%s': owner '%s', causer '%s' and overlap '%s'."), 
			*GetNameSafe(MeleeScan), *GetNameSafe(Owner), *GetNameSafe(Causer), *GetNameSafe(OverlapComponent));			
	}
	else
	{
		const FVector ShapeDimensions = BuildShapeDimensions();
		
		MeleeScan = UNinjaCombatMeleeScan::NewInstance(
			ScanClass, Owner, Owner, Causer, ScanMeshComponent, ScanSocketNames, 
			ScanChannels, ScanMode, ShapeDimensions, Duration);
		
		UE_LOG(LogNinjaCombatMeleeScan, Verbose, TEXT("Created Melee Scan '%s': owner '%s', causer '%s' and mesh '%s'."), 
			*GetNameSafe(MeleeScan), *GetNameSafe(Owner), *GetNameSafe(Causer), *GetNameSafe(ScanMeshComponent));			
	}

	if (IsValid(MeleeScan))
	{
		MeleeScan->AppendGameplayTags(MeleeScanTags);
		MeleeScan->SetTrailGameplayCue(MeleeScanGameplayCueTag);
		MeleeScan->SetMeleeHitOverride(MeleeHitClassOverride);
	}
	
	return MeleeScan;
}

FVector UAnimNotifyState_MeleeScan::BuildShapeDimensions() const
{
	FVector ShapeDimensions = FVector::ZeroVector;
	switch (ScanMode)
	{
	case EMeleeScanMode::LineTrace:
		ShapeDimensions = FVector::ZeroVector;
		break;
	case EMeleeScanMode::BoxSweep:
		ShapeDimensions = BoxHalfExtent;
		break;
	case EMeleeScanMode::CapsuleSweep:
		ShapeDimensions = CapsuleExtent;
		break;
	case EMeleeScanMode::SphereSweep:
		ShapeDimensions.X = SphereRadius;
		break;
	default:
		const UEnum* Enum = StaticEnum<EMeleeScanMode>();
		UE_LOG(LogNinjaCombatMeleeScan, Error, TEXT("Cannot build shape dimensions for Melee Scan Mode: %s!"), *Enum->GetValueAsString(ScanMode));
		break;
	}
	return ShapeDimensions;
}

void UAnimNotifyState_MeleeScan::HandleTimeExpired(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation)
{
	Super::HandleTimeExpired(MeshComp, Animation);
	EndMeleeScan(MeshComp);
}

void UAnimNotifyState_MeleeScan::EndMeleeScan(USkeletalMeshComponent* MeshComp)
{
	if (!bHasStarted || bHasEnded)
	{
		return;
	}
	
	const AActor* Owner = MeshComp->GetOwner();
	if (!IsValid(Owner) || RequestId == INDEX_NONE)
	{
		return;
	}

	UNinjaCombatManagerComponent* CombatManager = UNinjaCombatFunctionLibrary::GetCombatManagerComponent(Owner);
	if (!IsValid(CombatManager))
	{
		return;
	}
	
	CombatManager->CancelMeleeScanRequest(RequestId);
	bHasEnded = true;
	
	ScanMeshComponent = nullptr;
	OverlapComponent = nullptr;
}

FString UAnimNotifyState_MeleeScan::GetNotifyName_Implementation() const
{
	return "Melee Scan";
}

#if WITH_EDITOR
bool UAnimNotifyState_MeleeScan::CanEditChange(const FProperty* InProperty) const
{
	if (!Super::CanEditChange(InProperty))
	{
		return false;
	}

	const FName PropertyName = InProperty->GetFName();

	// Weapon query only valid when source is Weapon.
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_MeleeScan, WeaponQuery))
	{
		return Source == ECombatAbilitySource::Weapon;
	}

	// Component tag only valid if enabled.
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_MeleeScan, ComponentTag))
	{
		return bUsesComponentTag;
	}

	// Socket prefix only applies to mesh-based scans.
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_MeleeScan, ScanSocketPrefix))
	{
		return ScanMode != EMeleeScanMode::ComponentOverlap;
	}

	// Shape params: box has to match box sweep.
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_MeleeScan, BoxHalfExtent))
	{
		return ScanMode == EMeleeScanMode::BoxSweep;
	}

	// Shape params: capsule has to match capsule sweep.
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_MeleeScan, CapsuleExtent))
	{
		return ScanMode == EMeleeScanMode::CapsuleSweep;
	}

	// Shape params: sphere has to match sphere sweep.
	if (PropertyName == GET_MEMBER_NAME_CHECKED(UAnimNotifyState_MeleeScan, SphereRadius))
	{
		return ScanMode == EMeleeScanMode::SphereSweep;
	}

	return true;
}

EDataValidationResult UAnimNotifyState_MeleeScan::IsDataValid(FDataValidationContext& Context) const
{
	EDataValidationResult Result = Super::IsDataValid(Context);

	auto MarkInvalid = [&Result]()
	{
		Result = EDataValidationResult::Invalid;
	};

	auto MarkWarning = [&Result]()
	{
		if (Result != EDataValidationResult::Invalid)
		{
			Result = EDataValidationResult::NotValidated;
		}
	};

	if (Source == ECombatAbilitySource::Weapon && WeaponQuery.IsEmpty())
	{
		Context.AddError(NSLOCTEXT("MeleeScanValidation", "WeaponQueryMissing", "Weapon source selected but Weapon Query is empty."));
		MarkInvalid();
	}

	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		if (bUsesComponentTag && !ComponentTag.IsValid())
		{
			Context.AddError(NSLOCTEXT("MeleeScanValidation", "OverlapMissingComponentTag", "Component overlap scan requires a valid Component Tag."));
			MarkInvalid();
		}
	}
	else
	{
		if (ScanSocketPrefix.IsNone())
		{
			Context.AddError(NSLOCTEXT("MeleeScanValidation", "SocketPrefixMissing", "Socket-based scan requires a valid socket prefix."));
			MarkInvalid();
		}

		if (ScanChannels.IsEmpty())
		{
			Context.AddWarning(NSLOCTEXT("MeleeScanValidation", "NoScanChannels", "No collision channels are selected for this melee scan."));
			MarkWarning();
		}
	}

	if (ScanMode == EMeleeScanMode::BoxSweep && BoxHalfExtent.IsNearlyZero())
	{
		Context.AddWarning(NSLOCTEXT("MeleeScanValidation", "BoxExtentZero", "Box sweep half extents are zero or very small."));
		MarkWarning();
	}

	if (ScanMode == EMeleeScanMode::CapsuleSweep && CapsuleExtent.IsNearlyZero())
	{
		Context.AddWarning(NSLOCTEXT("MeleeScanValidation", "CapsuleExtentZero", "Capsule sweep dimensions are zero or very small."));
		MarkWarning();
	}

	if (ScanMode == EMeleeScanMode::SphereSweep && SphereRadius <= 0.f)
	{
		Context.AddError(NSLOCTEXT("MeleeScanValidation", "SphereRadiusInvalid", "Sphere sweep radius must be greater than zero."));
		MarkInvalid();
	}

	if (!IsValid(MeleeScanClass))
	{
		Context.AddWarning(NSLOCTEXT("MeleeScanValidation", "MissingScanClass", "No Melee Scan class is assigned. The default class will be used."));
		MarkWarning();
	}

	return Result;
}
#endif
