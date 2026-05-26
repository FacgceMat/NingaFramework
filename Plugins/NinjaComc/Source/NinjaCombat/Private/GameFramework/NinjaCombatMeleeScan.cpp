// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatMeleeScan.h"

#include "GameplayEffect.h"
#include "KismetTraceUtils.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatSettings.h"
#include "NinjaCombatTags.h"
#include "Components/BoxComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/MeshComponent.h"
#include "Components/ShapeComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"

UNinjaCombatMeleeScan::UNinjaCombatMeleeScan()
{
	bEnableDebug = false;
	bAllowMultipleHitsOnSameTarget = false;
	bApplyLeniency = false;
	ScanChannels.Append(GetDefault<UNinjaCombatSettings>()->MeleeScanChannels);
	ScanMode = EMeleeScanMode::SphereSweep;
	Duration = 1.5f;
	Leniency = 0.f;
	TrailGameplayCueTag = Tag_GameplayCue_Combat_MeleeTrails;
	MeleeScanTags = FGameplayTagContainer::EmptyContainer;
}

UNinjaCombatMeleeScan* UNinjaCombatMeleeScan::NewInstance(const TSubclassOf<UNinjaCombatMeleeScan> MeleeScanClass,
	AActor* Owner, AActor* Instigator, AActor* Causer, UMeshComponent* ScanMesh, const TArray<FName>& SocketNames,
	const TArray<TEnumAsByte<ECollisionChannel>> ScanChannels, const EMeleeScanMode ScanMode, const FVector ShapeDimensions, 
	const float Duration)
{
	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		UE_LOG(LogNinjaCombatMeleeScan, Error, TEXT("This factory function is not compatible with component overlaps! Use NewComponentOverlapInstance instead."));
		return nullptr;
	}
	
	const UClass* SafeMeleeScanClass = IsValid(MeleeScanClass) ? MeleeScanClass.Get() : StaticClass(); 
	UNinjaCombatMeleeScan* MeleeScan = NewObject<UNinjaCombatMeleeScan>(Owner, SafeMeleeScanClass);
	
	MeleeScan->ScanOwner = Owner;
	MeleeScan->Instigator = Cast<APawn>(Instigator);
	MeleeScan->Causer = Causer;
	MeleeScan->ScanMesh = ScanMesh;
	MeleeScan->SocketNames = SocketNames;
	MeleeScan->ScanChannels = ScanChannels;
	MeleeScan->ScanMode = ScanMode;
	MeleeScan->Duration = Duration;
	
	switch (ScanMode)
	{
		case EMeleeScanMode::BoxSweep:
		{
			MeleeScan->ScanShape = FCollisionShape::MakeBox(ShapeDimensions);
			break;
		}
		case EMeleeScanMode::CapsuleSweep:
		{
			MeleeScan->ScanShape = FCollisionShape::MakeCapsule(ShapeDimensions);
			break;
		}
		case EMeleeScanMode::SphereSweep:
		{
			const float SphereRadius = ShapeDimensions.X;
			MeleeScan->ScanShape = FCollisionShape::MakeSphere(SphereRadius);
			break;
		}
		default:
		{
			const UEnum* Enum = StaticEnum<EMeleeScanMode>(); 
			UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Melee Scan has an unsupported mode: %s!"), *Enum->GetValueAsString(ScanMode));
			break;	
		}
	}
	
	MeleeScan->SnapshotSocketPositions();
	return MeleeScan;
}

UNinjaCombatMeleeScan* UNinjaCombatMeleeScan::NewComponentOverlapInstance(const TSubclassOf<UNinjaCombatMeleeScan> MeleeScanClass, 
	AActor* Owner, AActor* Instigator, AActor* Causer, UShapeComponent* OverlapComponent, const float Duration)
{
	const UClass* SafeClass = IsValid(MeleeScanClass) ? MeleeScanClass.Get() : StaticClass();
	UNinjaCombatMeleeScan* MeleeScan = NewObject<UNinjaCombatMeleeScan>(Owner, SafeClass);

	MeleeScan->ScanOwner = Owner;
	MeleeScan->Instigator = Cast<APawn>(Instigator);
	MeleeScan->Causer = Causer;
	MeleeScan->ScanMode = EMeleeScanMode::ComponentOverlap;
	MeleeScan->OverlapComponent = OverlapComponent;
	MeleeScan->Duration = Duration;

	return MeleeScan;	
}

void UNinjaCombatMeleeScan::GetOwnedGameplayTags(FGameplayTagContainer& TagContainer) const
{
	TagContainer = MeleeScanTags;
}

bool UNinjaCombatMeleeScan::IsParry() const
{
	return MeleeScanTags.HasTagExact(Tag_Combat_State_Parry_Attacker);
}

bool UNinjaCombatMeleeScan::CanBeParried() const
{
	return MeleeScanTags.HasTagExact(Tag_Combat_State_Parry_Victim); 
}

void UNinjaCombatMeleeScan::AppendGameplayTags(const FGameplayTagContainer TagsToAdd)
{
	MeleeScanTags.AppendTags(TagsToAdd);
}

void UNinjaCombatMeleeScan::AddLeniency(const float NewLeniency)
{
	bApplyLeniency = NewLeniency > 0.f;
	Leniency = NewLeniency;
}

void UNinjaCombatMeleeScan::ScanForTargets_Implementation(TArray<FHitResult>& OutHits)
{
	if (!IsValid(ScanOwner))
	{
		return;
	}

	const UWorld* World = ScanOwner->GetWorld();
	if (!IsValid(World))
	{
		return;
	}

	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		ScanUsingComponentOverlap(OutHits);
		return;
	}

	const FCollisionObjectQueryParams ObjectParams = CreateObjectParams();
	const FCollisionQueryParams TraceParams = CreateTraceParams();

	for (const FName& SocketName : SocketNames)
	{
		ScanSocket(SocketName, OutHits, ObjectParams, TraceParams);
	}
}

void UNinjaCombatMeleeScan::ScanUsingComponentOverlap(TArray<FHitResult>& OutHits)
{
	if (!ensureMsgf(IsValid(OverlapComponent), TEXT("Missing overlap component for component overlap scan!")))
	{
		return;
	}

	DrawComponentOverlap();
	
	const TArray<FOverlapInfo>& Overlaps = OverlapComponent->GetOverlapInfos();
	const TArray<AActor*> IgnoredActors = GetIgnoredActors();

	for (const FOverlapInfo& Overlap : Overlaps)
	{
		AActor* OtherActor = Overlap.OverlapInfo.GetActor();
		if (!IsValid(OtherActor) || IgnoredActors.Contains(OtherActor))
		{
			continue;
		}

		FHitResult ResolvedHit;
		if (ResolveOverlapHit(Overlap, ResolvedHit))
		{
			TryRegisterHit(ResolvedHit, OutHits);
		}
	}
}

bool UNinjaCombatMeleeScan::ResolveOverlapHit(const FOverlapInfo& Overlap, FHitResult& OutHit) const
{
	const AActor* TargetActor = Overlap.OverlapInfo.GetActor();
	const UPrimitiveComponent* TargetComponent = Overlap.OverlapInfo.GetComponent();
	
	if (!IsValid(TargetActor))
	{
		return false;
	}
	
	const FVector StartLocation = OverlapComponent->GetComponentLocation();
	FVector EndLocation;
	
	if (IsValid(TargetComponent))
	{
		EndLocation = TargetComponent->Bounds.Origin;
	}
	else
	{
		EndLocation = TargetActor->GetRootComponent()->Bounds.Origin;
	}
	
	TArray<FHitResult> Hits;
	
	const FCollisionObjectQueryParams ObjectParams = CreateObjectParams();
	const FCollisionShape ResolutionShape = MakeResolutionShapeFromComponent();
	const FCollisionQueryParams QueryParams = CreateTraceParams();
	
	GetWorld()->SweepMultiByObjectType(Hits, StartLocation, EndLocation, FQuat::Identity, ObjectParams, ResolutionShape, QueryParams);
	DrawResolutionShape(StartLocation, EndLocation, ResolutionShape);

	return SelectResolvedHit(Overlap, Hits, OutHit);
}

FCollisionShape UNinjaCombatMeleeScan::MakeResolutionShapeFromComponent() const
{
	static constexpr float FallbackSphereRadius = 5.f; 
	if (!ensureMsgf(IsValid(OverlapComponent), TEXT("Missing overlap component for component overlap scan!")))
	{
		return FCollisionShape::MakeSphere(FallbackSphereRadius);
	}
	
	const USphereComponent* Sphere = Cast<USphereComponent>(OverlapComponent);
	if (IsValid(Sphere))
	{
		const float Radius = FMath::Max(2.f, Sphere->GetScaledSphereRadius() * 0.5f);
		return FCollisionShape::MakeSphere(Radius);
	}

	const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(OverlapComponent);
	if (IsValid(Capsule))
	{
		const float Radius = FMath::Max(2.f, Capsule->GetScaledCapsuleRadius() * 0.5f);
		const float HalfHeight = FMath::Max(4.f, Capsule->GetScaledCapsuleHalfHeight() * 0.25f);
		return FCollisionShape::MakeCapsule(Radius, HalfHeight);
	}

	const UBoxComponent* Box = Cast<UBoxComponent>(OverlapComponent);
	if (IsValid(Box))
	{
		const FVector Extent = Box->GetScaledBoxExtent() * 0.5;
		return FCollisionShape::MakeBox(Extent);
	}

	return FCollisionShape::MakeSphere(FallbackSphereRadius);
}

bool UNinjaCombatMeleeScan::SelectResolvedHit(const FOverlapInfo& Overlap, const TArray<FHitResult>& Hits, FHitResult& OutHit) const
{
	const AActor* TargetActor = Overlap.OverlapInfo.GetActor();
	const UPrimitiveComponent* TargetComponent = Overlap.OverlapInfo.GetComponent();

	FHitResult FallbackHit;
	bool bHasFallback = false;

	for (const FHitResult& Hit : Hits)
	{
		// Not even the same actor. Ignore this one.
		if (Hit.GetActor() != TargetActor)
		{
			continue;
		}

		// Best case: exact component match. Great! =)
		if (TargetComponent && Hit.GetComponent() == TargetComponent)
		{
			OutHit = Hit;
			return true;
		}

		// Acceptable fallback: actor match. 
		if (!bHasFallback)
		{
			FallbackHit = Hit;
			bHasFallback = true;
		}
	}

	if (bHasFallback)
	{
		OutHit = FallbackHit;
		return true;
	}

	return false;
}

void UNinjaCombatMeleeScan::ScanSocket(const FName& SocketName, TArray<FHitResult>& OutHits, const FCollisionObjectQueryParams& ObjectParams, const FCollisionQueryParams& TraceParams)
{
	if (!IsValid(ScanMesh))
	{
		UE_LOG(LogNinjaCombatMeleeScan, Error, TEXT("Trying to scan socket %s, but no scan mesh available!"), *SocketName.ToString());
		return;
	}
	
	const FVector SocketPosition = ScanMesh->GetSocketLocation(SocketName);
	const FQuat SocketRotation = ScanMesh->GetSocketQuaternion(SocketName);
	const FVector* LastSocketPositionPtr = LastSocketPositions.Find(SocketName);

	if (!LastSocketPositionPtr)
	{
		LastSocketPositions.Add(SocketName, SocketPosition);
		return;
	}

	const FVector LastSocketPosition = *LastSocketPositionPtr;
	LastSocketPositions[SocketName] = SocketPosition;

	TArray<FHitResult> HitResults;

	if (ScanMode == EMeleeScanMode::LineTrace)
	{
		PerformLineTracesForSocket(SocketName, LastSocketPosition, SocketPosition, HitResults, ObjectParams, TraceParams);
	}
	else
	{
		GetWorld()->SweepMultiByObjectType(HitResults, LastSocketPosition, SocketPosition, SocketRotation, ObjectParams, GetScanCollisionShape(), TraceParams);
		DrawScanSweep(LastSocketPosition, SocketPosition);
	}

	for (const FHitResult& Hit : HitResults)
	{
		TryRegisterHit(Hit, OutHits);
	}
}

void UNinjaCombatMeleeScan::PerformLineTracesForSocket(const FName& SocketName, const FVector& LastSocketPosition, const FVector& SocketPosition,
	TArray<FHitResult>& OutHitResults, const FCollisionObjectQueryParams& ObjectParams, const FCollisionQueryParams& TraceParams)
{
	const int32 SocketIdx = SocketNames.IndexOfByKey(SocketName);
	const auto TraceBetween = [&](const int32 OtherIdx)
	{
		const FVector PreviousPosition = ScanMesh->GetSocketLocation(SocketNames[OtherIdx]);
		GetWorld()->LineTraceMultiByObjectType(OutHitResults, SocketPosition, PreviousPosition, ObjectParams, TraceParams);
		DrawScanLine(LastSocketPosition, PreviousPosition);
	};

	if (SocketNames.IsValidIndex(SocketIdx - 1))
	{
		TraceBetween(SocketIdx - 1);
	}
	else if (SocketNames.IsValidIndex(SocketIdx + 1))
	{
		TraceBetween(SocketIdx + 1);
	}

	GetWorld()->LineTraceMultiByObjectType(OutHitResults, LastSocketPosition, SocketPosition, ObjectParams, TraceParams);
	DrawScanLine(LastSocketPosition, SocketPosition);
}

bool UNinjaCombatMeleeScan::TryRegisterHit(const FHitResult& NewHit, TArray<FHitResult>& OutHits)
{
	if (!bAllowMultipleHitsOnSameTarget)
	{
		const bool bAlreadyRegisteredThisFrame = OutHits.ContainsByPredicate([&](const FHitResult& Hit){ return Hit.GetActor() == NewHit.GetActor(); });
		if (bAlreadyRegisteredThisFrame)
		{
			return false;
		}

		const bool bAlreadyRegisteredBefore = ConsolidatedHits.ContainsByPredicate([&](const FHitResult& Hit) { return Hit.GetActor() == NewHit.GetActor(); });
		if (bAlreadyRegisteredBefore)
		{
			return false;
		}
	}

	OutHits.Add(NewHit);
	ConsolidatedHits.Add(NewHit);
	DrawNewTarget(NewHit);

	return true;
}

TArray<AActor*> UNinjaCombatMeleeScan::GetIgnoredActors_Implementation() const
{
	TArray<AActor*> IgnoredActors;

	if (IsValid(ScanOwner))
	{
		ScanOwner->GetAttachedActors(IgnoredActors);
		IgnoredActors.Add(ScanOwner);	
	}
	
	return IgnoredActors;
}

TSubclassOf<UGameplayEffect> UNinjaCombatMeleeScan::GetMeleeHitOverride() const
{
	return MeleeHitOverride;
}

void UNinjaCombatMeleeScan::SetMeleeHitOverride(const TSubclassOf<UGameplayEffect>& NewMeleeHitOverride)
{
	if (IsValid(NewMeleeHitOverride))
	{
		MeleeHitOverride = NewMeleeHitOverride;	
	}
}

void UNinjaCombatMeleeScan::SetTrailGameplayCue(const FGameplayTag NewTrailGameplayCueTag)
{
	if (NewTrailGameplayCueTag.IsValid())
	{
		TrailGameplayCueTag = NewTrailGameplayCueTag;
	}
}

void UNinjaCombatMeleeScan::SnapshotSocketPositions()
{
	for (const FName& SocketName : SocketNames)
	{
		if (ScanMesh->DoesSocketExist(SocketName))
		{
			const FVector Location = ScanMesh->GetSocketLocation(SocketName);
			LastSocketPositions.Add(SocketName, Location);
		}
	}
}

bool UNinjaCombatMeleeScan::HasValidScanData() const
{
	if (ScanOwner == nullptr)
	{
		UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Melee Scan requires a a valid Scan Owner."));
		return false;
	}

	if (ScanMode == EMeleeScanMode::ComponentOverlap)
	{
		if (!IsValid(OverlapComponent))
		{
			UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Component overlap scan requires a valid overlap component."));
			return false;
		}

		return true;
	}	
	
	if (ScanMesh == nullptr)
	{
		UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Melee Scan requires a valid Mesh Component."));
		return false;
	}
	
	if (SocketNames.IsEmpty())
	{
		UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Melee Scan requires at least one Socket name."));
		return false;
	}	
	
	for (const FName& SocketName : SocketNames)
	{
		if (!ScanMesh->DoesSocketExist(SocketName))
		{
			UE_LOG(LogNinjaCombatMeleeScan, Warning, TEXT("Mesh %s does not have socket %s."), *GetNameSafe(ScanMesh), *SocketName.ToString());
			return false;
		}
	}

	return true;
}

FCollisionShape UNinjaCombatMeleeScan::GetScanCollisionShape() const
{
	if (!bApplyLeniency || Leniency <= 0.f)
	{
		// No leniency so we return our unchanged shape.
		return ScanShape;
	}

	FCollisionShape AdjustedShape = ScanShape;
	if (AdjustedShape.IsSphere())
	{
		const float ModifiedRadius = AdjustedShape.GetSphereRadius() + Leniency;
		AdjustedShape.SetSphere(ModifiedRadius);
	}
	else if (AdjustedShape.IsCapsule())
	{
		const float ModifiedRadius = AdjustedShape.GetCapsuleRadius() + Leniency;
		AdjustedShape.SetCapsule(ModifiedRadius, AdjustedShape.GetCapsuleHalfHeight());
	}
	else if (AdjustedShape.IsBox())
	{
		// How annoying is the fact that we need to do this conversion between FVector and FVector3f?
		//
		const FVector BaseExtent = AdjustedShape.GetExtent();
		FVector3f Extent = FVector3f(BaseExtent.X, BaseExtent.Y, BaseExtent.Z);
		Extent += FVector3f(Leniency, Leniency, Leniency * 0.5f);
		AdjustedShape.SetBox(Extent);
	}

	return AdjustedShape;
}

FCollisionObjectQueryParams UNinjaCombatMeleeScan::CreateObjectParams() const
{
	FCollisionObjectQueryParams QueryParams;
	for (const TEnumAsByte<ECollisionChannel>& Channel : ScanChannels)
	{
		if (QueryParams.IsValidObjectQuery(Channel))
		{
			QueryParams.AddObjectTypesToQuery(Channel);	
		}
	}

	return QueryParams;
}

FCollisionQueryParams UNinjaCombatMeleeScan::CreateTraceParams() const
{
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(GetCombatTargets));
	TraceParams.TraceTag = TEXT("MeleeScanTrace");
	TraceParams.bReturnPhysicalMaterial = true;
	TraceParams.bFindInitialOverlaps = true;
	TraceParams.bTraceComplex = HasMatchingGameplayTag(Tag_Combat_MeleeScan_ComplexGeometry);

	TArray<AActor*> IgnoredActors = GetIgnoredActors();
	for (const AActor* AttachedActor : IgnoredActors)
	{
		TraceParams.AddIgnoredActor(AttachedActor);
	}
	
	return TraceParams;
}

void UNinjaCombatMeleeScan::DrawScanLine(const FVector& StartPosition, const FVector& EndPosition) const
{
#if WITH_EDITOR
	if (bEnableDebug)
	{
		const UWorld* World = ScanOwner->GetWorld();
		const float LifeTime = GetDefault<UNinjaCombatSettings>()->MeleeScanDebugDuration;
		::DrawDebugLine(World, StartPosition, EndPosition, FColor::Red, false, LifeTime);
	}
#endif
}

void UNinjaCombatMeleeScan::DrawScanSweep(const FVector& StartPosition, const FVector& EndPosition) const
{
	DrawDebugSweptShape(StartPosition, EndPosition, GetScanCollisionShape(), FColor::Red);
}

void UNinjaCombatMeleeScan::DrawResolutionShape(const FVector& StartPosition, const FVector& EndPosition, const FCollisionShape ResolutionShape) const
{
	DrawDebugSweptShape(StartPosition, EndPosition, ResolutionShape, FColor::Red);
}

void UNinjaCombatMeleeScan::DrawDebugSweptShape(const FVector& StartPosition, const FVector& EndPosition, const FCollisionShape& Shape, const FColor& Color) const
{
#if WITH_EDITOR
	if (!bEnableDebug)
	{
		return;
	}

	const UWorld* World = ScanOwner ? ScanOwner->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	constexpr bool bPersistentLines = false;
	const float LifeTime = GetDefault<UNinjaCombatSettings>()->MeleeScanDebugDuration;

	if (Shape.IsBox())
	{
		::DrawDebugSweptBox(World, StartPosition, EndPosition, FRotator::ZeroRotator, Shape.GetExtent(), Color, bPersistentLines, LifeTime);
	}
	else if (Shape.IsSphere() || Shape.IsCapsule())
	{
		const FVector TraceDirection = EndPosition - StartPosition;
		const float Distance = TraceDirection.Size();

		if (Distance <= KINDA_SMALL_NUMBER)
		{
			return;
		}

		const float Radius = Shape.IsSphere() ? Shape.GetSphereRadius() : Shape.GetCapsuleRadius();
		const float BaseHalfHeight = Shape.IsSphere() ? Radius : Shape.GetCapsuleHalfHeight();

		const float SweptHalfHeight = Distance * 0.5f + BaseHalfHeight;
		const FVector Center = StartPosition + TraceDirection * 0.5f;
		const FQuat CapsuleRotation = FRotationMatrix::MakeFromZ(TraceDirection).ToQuat();

		::DrawDebugCapsule(World, Center, SweptHalfHeight, Radius, CapsuleRotation, Color, bPersistentLines, LifeTime);
	}
#endif
}

void UNinjaCombatMeleeScan::DrawComponentOverlap() const
{
#if WITH_EDITOR
	if (!bEnableDebug || !IsValid(OverlapComponent))
	{
		return;
	}
	
	const UWorld* World = ScanOwner ? ScanOwner->GetWorld() : nullptr;
	if (!World)
	{
		return;
	}

	constexpr bool bPersistentLines = false;
	const float LifeTime = GetDefault<UNinjaCombatSettings>()->MeleeScanDebugDuration;
	const FTransform& Transform = OverlapComponent->GetComponentTransform();

	if (const USphereComponent* Sphere = Cast<USphereComponent>(OverlapComponent))
	{
		::DrawDebugSphere(World,Transform.GetLocation(), Sphere->GetScaledSphereRadius(), 12, FColor::Yellow, bPersistentLines, LifeTime);
	}
	else if (const UCapsuleComponent* Capsule = Cast<UCapsuleComponent>(OverlapComponent))
	{
		::DrawDebugCapsule(World,Transform.GetLocation(), Capsule->GetScaledCapsuleHalfHeight(), Capsule->GetScaledCapsuleRadius(), Transform.GetRotation(), FColor::Yellow, bPersistentLines, LifeTime);
	}
	else if (const UBoxComponent* Box = Cast<UBoxComponent>(OverlapComponent))
	{
		::DrawDebugBox(World, Transform.GetLocation(), Box->GetScaledBoxExtent(), Transform.GetRotation(), FColor::Yellow, bPersistentLines, LifeTime);
	}	
#endif	
}

void UNinjaCombatMeleeScan::DrawNewTarget(const FHitResult& NewHit) const
{
#if WITH_EDITOR
	if (!bEnableDebug)
	{
		return;
	}
	
	const float LifeTime = GetDefault<UNinjaCombatSettings>()->MeleeScanDebugDuration;
	const UWorld* World = ScanOwner->GetWorld();
	const FVector StartPosition = NewHit.Location;
	DrawDebugSphere(World, StartPosition, 24.f, 12.f, FColor::Emerald, false, LifeTime);

	if (IsValid(GEngine))
	{
		const FString Message = FString::Printf(TEXT("Hit: %s (%s)"), *GetNameSafe(NewHit.GetActor()), *GetNameSafe(NewHit.GetComponent()));
		GEngine->AddOnScreenDebugMessage(INDEX_NONE, LifeTime, FColor::Green, Message);
	}
#endif
}