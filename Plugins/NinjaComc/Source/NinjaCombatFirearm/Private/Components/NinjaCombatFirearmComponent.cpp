// Ninja Bear Studio Inc., all rights reserved.
#include "Components/NinjaCombatFirearmComponent.h"

#include "AbilitySystemComponent.h"
#include "AbilitySystemInterface.h"
#include "GameplayCueManager.h"
#include "GameplayEffect.h"
#include "NinjaCombatFirearmFunctionLibrary.h"
#include "NinjaCombatFirearmLogs.h"
#include "NinjaCombatFirearmTags.h"
#include "AbilitySystem/Effects/CombatEffect_RangedHit.h"
#include "Animation/AnimMontage.h"
#include "Components/NinjaCombatAmmoStorageComponent.h"
#include "Data/NinjaCombatFirearmDataAsset.h"
#include "Data/NinjaCombatPhysicalMaterial.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Controller.h"
#include "GameFramework/NinjaCombatAim.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/CombatAimIntentProviderInterface.h"
#include "Interfaces/CombatWeaponInterface.h"
#include "Net/UnrealNetwork.h"
#include "Types/FCombatImpactCosmeticsTableRow.h"

FName UNinjaCombatFirearmComponent::AimName = TEXT("WeaponAim");

UNinjaCombatFirearmComponent::UNinjaCombatFirearmComponent(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);

	bAmmoPredictionInitialized = false;
	bFireStartedPredicted = false;
	bAppliedGameplayCue = false;
	AmmoReconciliationWindow = 0.25f;
	AimDirectionDegreesThreshold = 2.f;
	AimDirectionDotThreshold = 0.f;
	CursorDeltaThreshold = 25.f;
	
	AbilityActivationMode = EShootAbilityActivationMode::GameplayEvent;
	ShootAbilityEventTag = Tag_Combat_Event_OpenFire;
	ShootAbilityTags = FGameplayTagContainer(Tag_Combat_Ability_Shoot);
	
	Aim = CreateDefaultSubobject<UNinjaCombatAim>(AimName);
	AimAssist = nullptr;
	
	LastFireTime = -FLT_MAX;
	CurrentSpreadFactor = 0.f;
	BurstCounter = 0;
}

void UNinjaCombatFirearmComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	
	DOREPLIFETIME(ThisClass, FirearmRepData);
	DOREPLIFETIME_CONDITION(ThisClass, AmmoRepData, COND_OwnerOnly);
}

void UNinjaCombatFirearmComponent::PostInitProperties()
{
	Super::PostInitProperties();
	RecomputeAimDotThreshold();
}

void UNinjaCombatFirearmComponent::BeginPlay()
{
	Super::BeginPlay();
	PreloadImpactTable();
	InitializeAmmo();
}

void UNinjaCombatFirearmComponent::TickComponent(const float DeltaTime, const ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	UpdateAimIntentFromProvider();
}

UActorComponent* UNinjaCombatFirearmComponent::GetAmmoStorageComponent() const
{
	const AActor* WeaponOwner = GetWeaponOwner();
	if (!IsValid(WeaponOwner))
	{
		UE_LOG(LogNinjaCombatFirearmComponent, Warning, TEXT("Weapon %s does not have an owner!"), 
			*GetNameSafe(GetFirearmData()));
	}
	
	return UNinjaCombatFirearmFunctionLibrary::GetAmmoStorageComponent(WeaponOwner);
}

void UNinjaCombatFirearmComponent::PreloadImpactTable()
{
	check(IsValid(FirearmData));
	
	const UDataTable* ImpactTable = FirearmData->ImpactTable;
	if (!IsValid(ImpactTable))
	{
		return;
	}
	
	TArray<FName> RowNames = ImpactTable->GetRowNames();
	for (const FName RowName : RowNames)
	{
		RequestRowLoad(RowName);
	}
}

void UNinjaCombatFirearmComponent::RequestRowLoad(FName RowName)
{
	if (LoadStates.Contains(RowName))
	{
		return;
	}
	
	check(IsValid(FirearmData));
	const UDataTable* ImpactTable = FirearmData->ImpactTable;
	if (!IsValid(ImpactTable))
	{
		return;
	}
	
	const FCombatImpactCosmeticsTableRow* Row = ImpactTable->FindRow<FCombatImpactCosmeticsTableRow>(RowName, TEXT("FirearmImpactTable"));
	if (!Row)
	{
		return;
	}

	TArray<FSoftObjectPath> AssetsToLoad;
	Row->GetSoftAssetPaths(AssetsToLoad);

	FImpactCosmeticLoadState& State = LoadStates.Add(RowName);
	
	State.Handle = StreamableManager.RequestAsyncLoad(AssetsToLoad, 
		FStreamableDelegate::CreateUObject(
			this, &ThisClass::OnRowLoadCompleted, RowName));
}

void UNinjaCombatFirearmComponent::OnRowLoadCompleted(const FName RowName)
{
	FImpactCosmeticLoadState* State = LoadStates.Find(RowName);
	if (!State)
	{
		return;
	}

	State->bLoaded = true;

	check(IsValid(FirearmData));
	const UDataTable* ImpactTable = FirearmData->ImpactTable;
	
	const FCombatImpactCosmeticsTableRow* Row = ImpactTable->FindRow<FCombatImpactCosmeticsTableRow>(RowName, TEXT("FirearmImpactCosmetics"));
	if (!Row)
	{
		return;
	}

	for (TFunction<void(const FCombatImpactCosmeticsTableRow&)>& Fn : State->PendingCallbacks)
	{
		Fn(*Row);
	}

	State->PendingCallbacks.Reset();
}

void UNinjaCombatFirearmComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	ClearCosmeticsCache();
	TryCancelShootAbility();
	Super::EndPlay(EndPlayReason);
}

const UNinjaCombatFirearmDataAsset* UNinjaCombatFirearmComponent::GetFirearmData() const
{
	return FirearmData;
}

void UNinjaCombatFirearmComponent::ClearCosmeticsCache()
{
	for (TPair<FName, FImpactCosmeticLoadState>& Pair : LoadStates)
	{
		if (Pair.Value.Handle.IsValid())
		{
			Pair.Value.Handle->ReleaseHandle();
		}
	}

	LoadStates.Reset();
}

void UNinjaCombatFirearmComponent::InitializeAmmo()
{
	if (!IsValid(FirearmData) || !WeaponOwnerHasAuthority())
	{
		return;
	}

	const int32 MaxAmmo = FMath::Max(0, FirearmData->AmmoLimit);
	const int32 InitialAmmo = FMath::Clamp(FirearmData->InitialAmmo, 0, MaxAmmo);

	const uint16 ClampedAmmo = static_cast<uint16>(InitialAmmo);

	AmmoRepData.SetAmmo(ClampedAmmo);
	LastAmmoSequenceId = AmmoRepData.GetAmmoSequenceId();
	
	SetPredictedAmmo(ClampedAmmo, true);
}

void UNinjaCombatFirearmComponent::TryOpenFire()
{
	if (!CanFire())
	{
		const float CooldownRemaining = GetFireCooldownRemaining();
		UE_LOG(LogNinjaCombatFirearmComponent, Log, TEXT("Weapon %s is not ready to fire (cooldown: %f)"), *GetNameSafe(FirearmData), CooldownRemaining);
		return;
	}

	if (WeaponOwnerHasAuthority())
	{
		FirearmRepData.SetWantsToFire(true);
		OnRep_FirearmRepData();
	}
	else if (WeaponOwnerIsLocallyControlled())
	{
		// We will predict this locally, but will sync server too.
		FirearmRepData.SetWantsToFire(true);
		OnRep_FirearmRepData();
		Server_SetFireIntent(true);
	}
}

void UNinjaCombatFirearmComponent::TryCeaseFire()
{
	if (WeaponOwnerHasAuthority())
	{
		FirearmRepData.SetWantsToFire(false);
		OnRep_FirearmRepData();
	}
	else if (WeaponOwnerIsLocallyControlled())
	{
		// We will predict this locally, but will sync server too.
		FirearmRepData.SetWantsToFire(false);
		OnRep_FirearmRepData();
		Server_SetFireIntent(false);
	}
}

void UNinjaCombatFirearmComponent::ConfirmOpenFire()
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	if (AmmoRepData.GetAmmo() <= 0)
	{
		return;
	}
	
	BurstCounter = 0;
	CurrentSpreadFactor = 0.f;
	
	const float TimeSeconds = GetWorld()->GetTimeSeconds();
	const float FireRate = GetFireRate();
	const int32 BurstSize = GetBurstSize();
	
	FirearmRepData.OpenFire(TimeSeconds, FireRate, BurstSize);
	HandleFiringIntentChanged();
}

void UNinjaCombatFirearmComponent::ConfirmOpenFirePredicted()
{
	if (bFireStartedPredicted)
	{
		// Already confirmed. We don't want to redo these things.
		return;
	}
	
	if (!WeaponOwnerIsPredictive())
	{
		return;
	}

	bFireStartedPredicted = true;
}

bool UNinjaCombatFirearmComponent::BuildReloadPlan(FCombatFirearmReloadPlan& OutPlan) const
{
	const UActorComponent* AmmoStorageComponent = GetAmmoStorageComponent();
	if (!IsValid(AmmoStorageComponent))
	{
		return false;
	}
	
	const int32 Desired = GetAmmoLimit() - GetCurrentAmmo();
	const int32 Available = ICombatAmmoStorageInterface::Execute_GetAvailableAmmo(AmmoStorageComponent, GetAmmoQuery());

	const int32 AmmoToGrant = FMath::Min(Desired, Available);
	if (AmmoToGrant <= 0)
	{
		return false;
	}

	const bool bSingleReload = GetFirearmData()->ReloadMode == ECombatFirearmReloadTrigger::Single;
	const int32 AmmoPerLoop = bSingleReload ? GetFirearmData()->AmmoAdded : AmmoToGrant;

	OutPlan.TotalAmmoToGrant = AmmoToGrant;
	OutPlan.AmmoPerLoop = AmmoPerLoop;

	if (bSingleReload)
	{
		// Make sure that will have more rounds than we need, in case the number is uneven.
		// In that case, the reload ability should handle the "ammo full" scenario.
		//
		OutPlan.TotalLoopsPlanned = FMath::DivideAndRoundUp(AmmoToGrant, AmmoPerLoop);
	}
	else
	{
		OutPlan.TotalLoopsPlanned = 1;
	}

	return true;
}

void UNinjaCombatFirearmComponent::ConfirmCeaseFire()
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}

	FirearmRepData.CeaseFire();
	HandleFiringIntentChanged();
}

void UNinjaCombatFirearmComponent::ConfirmCeaseFirePredicted()
{
	if (!WeaponOwnerIsPredictive())
	{
		return;
	}

	if (!bFireStartedPredicted)
	{
		return;
	}
	
	bFireStartedPredicted = false;
}

AActor* UNinjaCombatFirearmComponent::GetWeaponOwner() const
{
	return UNinjaCombatFirearmFunctionLibrary::GetFirearmOwner(this);
}

bool UNinjaCombatFirearmComponent::WeaponOwnerHasAuthority() const
{
	const AActor* WeaponOwner = GetWeaponOwner();
	return IsValid(WeaponOwner) && WeaponOwner->HasAuthority();
}

bool UNinjaCombatFirearmComponent::WeaponOwnerIsLocallyControlled() const
{
	const APawn* WeaponOwner = Cast<APawn>(GetWeaponOwner());
	return IsValid(WeaponOwner) && WeaponOwner->IsLocallyControlled();
}

bool UNinjaCombatFirearmComponent::WeaponOwnerIsPredictive() const
{
	return !WeaponOwnerHasAuthority() && WeaponOwnerIsLocallyControlled();
}

bool UNinjaCombatFirearmComponent::WantsToFire() const
{
	return FirearmRepData.WantsToFire();
}

bool UNinjaCombatFirearmComponent::IsFiring() const
{
	return FirearmRepData.IsFiring();
}

bool UNinjaCombatFirearmComponent::IsPredictivelyFiring() const
{
	return bFireStartedPredicted;	
}

const FCombatFirearmRepData& UNinjaCombatFirearmComponent::GetReplicatedFireData() const
{
	return FirearmRepData;
}

UAnimMontage* UNinjaCombatFirearmComponent::GetFireMontage() const
{
	return FireMontage;
}

UAnimMontage* UNinjaCombatFirearmComponent::GetReloadMontage() const
{
	return ReloadMontage;
}

float UNinjaCombatFirearmComponent::CalculateFireMontagePlayRate(const FName SectionName) const
{
	if (!IsValid(FireMontage))
	{
		return 1.f;
	}

	const float FireRate = GetFireRate();
	if (FireRate <= 0.f)
	{
		return 1.f;
	}

	float EffectiveSectionLength = FireMontage->GetPlayLength();
	if (SectionName != NAME_None)
	{
		const int32 SectionIndex = FireMontage->GetSectionIndex(SectionName);
		if (SectionIndex != INDEX_NONE)
		{
			const FCompositeSection& Section = FireMontage->GetAnimCompositeSection(SectionIndex);
			const float SectionStartTime = Section.GetTime();

			float SectionEndTime = FireMontage->GetPlayLength();
			if (SectionIndex + 1 < FireMontage->CompositeSections.Num())
			{
				SectionEndTime = FireMontage->CompositeSections[SectionIndex + 1].GetTime();
			}

			// Calculate the effective length, using details from the composite section.
			//
			// For some reason, this seems to be more reliable than simply using "Montage->GetSectionLength",
			// especially when the desired montage section is not the very first one in the asset.
			//
			EffectiveSectionLength = FMath::Max(SectionEndTime - SectionStartTime, KINDA_SMALL_NUMBER);
		}
	}

	const float ShotInterval = 1.0f / FireRate;
	return EffectiveSectionLength / ShotInterval;
}

bool UNinjaCombatFirearmComponent::CanFire() const
{
	if (!GetWorld())
	{
		return false;
	}

	if (PredictedAmmo == 0)
	{
		return false;
	}

	const float FireRate = GetFireRate();
	if (FireRate <= 0.f)
	{
		return false;
	}

	const float TimeNow = GetWorld()->GetTimeSeconds();
	const float FireDelta = 1.f / FireRate;
	return TimeNow - LastFireTime >= FireDelta;
}

float UNinjaCombatFirearmComponent::GetCurrentPrecision() const
{
	const float BasePrecision = GetBasePrecision();
	const float MaxSpread = GetMaxSpreadFactor();

	const float AppliedSpread = FMath::Clamp(CurrentSpreadFactor, 0.f, MaxSpread);
	return FMath::Clamp(BasePrecision - AppliedSpread, 0.f, 1.f);
}

float UNinjaCombatFirearmComponent::GetFireCooldownRemaining() const
{
	if (!GetWorld())
	{
		return 0.f;
	}

	const float FireRate = GetFireRate();
	if (FireRate <= 0.f)
	{
		return 0.f;
	}

	const float FireDelta = 1.f / FireRate;
	const float TimeSince = GetWorld()->GetTimeSeconds() - LastFireTime;

	return FMath::Max(0.f, FireDelta - TimeSince);
}

void UNinjaCombatFirearmComponent::NotifyShotFired()
{
	if (!GetWorld())
	{
		return;
	}

	LastFireTime = GetWorld()->GetTimeSeconds();

	const float SpreadGrowth = GetSpreadFactor();
	const float MaxSpread = GetMaxSpreadFactor();

	CurrentSpreadFactor = FMath::Min(CurrentSpreadFactor + SpreadGrowth, MaxSpread);
	BurstCounter++;	
	ConsumeAmmoForShot();
	
	if (!ShouldContinueFiring())
	{
		TryCeaseFire();
	}	
}

void UNinjaCombatFirearmComponent::ExecuteHitCueLocally(const FGameplayEffectContextHandle& ContextHandle) const
{
	if (!ContextHandle.GetHitResult())
	{
		// There's nothing we can do here without a valid hit result.
		return;
	}
	
	FGameplayCueParameters Params;
	Params.EffectContext = ContextHandle;
	Params.Location= ContextHandle.GetHitResult()->ImpactPoint;
	Params.Normal = ContextHandle.GetHitResult()->ImpactNormal;
	Params.SourceObject = this;
	Params.EffectCauser = GetOwner();
	Params.Instigator = GetWeaponOwner();
	
	AActor* CueTarget = ContextHandle.GetHitResult()->GetActor();
	UGameplayCueManager::ExecuteGameplayCue_NonReplicated(CueTarget, Tag_GameplayCue_Combat_Firearm_Hit, Params);
}

void UNinjaCombatFirearmComponent::Multicast_WorldHitCue_Implementation(const FGameplayEffectContextHandle& ContextHandle)
{
	ExecuteHitCueLocally(ContextHandle);
}

bool UNinjaCombatFirearmComponent::ShouldContinueFiring() const
{
	switch (GetFireMode())
	{
		case EShootAbilityFireMode::SingleShot: return false;
		case EShootAbilityFireMode::Burst: return BurstCounter < GetBurstSize();
		case EShootAbilityFireMode::Automatic: return WantsToFire();
	}
	return false;
}

EPenetrationResponse UNinjaCombatFirearmComponent::GetPenetrationResponse(const FHitResult& Hit, const float CurrentPenetrationPower, float& Resistance, float& RemainingPenetrationPower) const
{
	Resistance = 0.f;
	RemainingPenetrationPower = CurrentPenetrationPower;
	
	if (!Hit.bBlockingHit)
	{
		// If this is not a blocking hit, it should not affect penetration.
		return EPenetrationResponse::Ignore;
	}

	if (!Hit.PhysMaterial.IsValid())
	{
		// No physical material means we cannot reason about penetration.
		return EPenetrationResponse::Block;
	}

	const UNinjaCombatPhysicalMaterial* PhysMat = Cast<UNinjaCombatPhysicalMaterial>(Hit.PhysMaterial.Get());
	if (!IsValid(PhysMat))
	{
		// We don't have penetration data to reason about.
		return EPenetrationResponse::Block;
	}

	Resistance = PhysMat->PenetrationResistance;
	const float RemainingPower = FMath::Max(CurrentPenetrationPower - Resistance, 0.f);
	RemainingPenetrationPower = RemainingPower;

	if (RemainingPower <= 0.f)
	{	
		// We ran out of penetration power, so this is our final hit.
		return EPenetrationResponse::Block;
	}	
	
	// Eligible for penetration, but may still stop the bullet
	return EPenetrationResponse::Penetrate;	
}

float UNinjaCombatFirearmComponent::GetFireRate_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->FireRate : 1.f;
}

float UNinjaCombatFirearmComponent::GetBasePrecision_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->Precision : 1.f;
}

float UNinjaCombatFirearmComponent::GetSpreadFactor_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->SpreadFactor : 0.f;
}

float UNinjaCombatFirearmComponent::GetMaxSpreadFactor_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->MaxSpreadFactor : 0.f;
}

float UNinjaCombatFirearmComponent::GetSpreadAngle_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->SpreadAngle : 5.f;
}

float UNinjaCombatFirearmComponent::GetEffectiveDistance_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->EffectiveDistance : 1000.f;	
}

int32 UNinjaCombatFirearmComponent::GetPelletsPerShot_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->PelletsPerShot : 1;
}

EShootAbilityFireMode UNinjaCombatFirearmComponent::GetFireMode_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->FireMode : EShootAbilityFireMode::SingleShot;
}

ECollisionChannel UNinjaCombatFirearmComponent::GetHitScanChannel_Implementation() const
{
	if (IsValid(FirearmData))
	{
		return FirearmData->HitScanChannel;
	}
	return ECC_Visibility;
}

int32 UNinjaCombatFirearmComponent::GetBurstSize_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->BurstSize : 1;
}

float UNinjaCombatFirearmComponent::GetPenetrationPower_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->PenetrationPower : 0;
}

FGameplayTagQuery UNinjaCombatFirearmComponent::GetAmmoQuery_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->AmmoQuery : FGameplayTagQuery::EmptyQuery;
}

int32 UNinjaCombatFirearmComponent::GetAmmoLimit_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->AmmoLimit : 0;
}

int32 UNinjaCombatFirearmComponent::GetInitialAmmo_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->InitialAmmo : 0;
}

float UNinjaCombatFirearmComponent::GetBasePelletDamage_Implementation() const
{
	return IsValid(FirearmData) ? FirearmData->BasePelletDamage : 0.f;
}

TSubclassOf<UGameplayEffect> UNinjaCombatFirearmComponent::GetDamageEffectClass_Implementation() const
{
	if (IsValid(FirearmData))
	{
		return FirearmData->DamageEffectClass;
	}
	return UCombatEffect_RangedHit::StaticClass();
}

bool UNinjaCombatFirearmComponent::HasNearBlast_Implementation() const
{
	if (IsValid(FirearmData))
	{
		return FirearmData->bEnableNearBlast;
	}
	return false;
}

float UNinjaCombatFirearmComponent::GetNearBlastRadius_Implementation() const
{
	if (IsValid(FirearmData))
	{
		return FirearmData->NearBlastRadius;
	}
	return 0.f;
}

float UNinjaCombatFirearmComponent::GetNearBlastAngle_Implementation() const
{
	if (IsValid(FirearmData))
	{
		return FirearmData->NearBlastAngle;
	}
	return 0.f;
}

void UNinjaCombatFirearmComponent::RequestImpactCosmetics(FName RowName, TFunction<void(const FCombatImpactCosmeticsTableRow&)> Callback)
{
	if (!IsValid(FirearmData) || !IsValid(FirearmData->ImpactTable))
	{
		return;
	}
	
	const UDataTable* ImpactTable = FirearmData->ImpactTable;
	const FName DefaultRowName = FirearmData->DefaultRowName;
	
	RowName = RowName == NAME_None ? DefaultRowName : RowName;
	FImpactCosmeticLoadState* State = LoadStates.Find(RowName);
	if (!State)
	{
		RequestRowLoad(RowName);
		State = LoadStates.Find(RowName);
	}

	if (!State)
	{
		if (RowName != DefaultRowName)
		{
			// Call this again, but this time using the default row.
			RequestImpactCosmetics(DefaultRowName, Callback);	
		}
		return;
	}

	const FCombatImpactCosmeticsTableRow* Row = ImpactTable->FindRow<FCombatImpactCosmeticsTableRow>(RowName, TEXT("FirearmImpactCosmetics"));
	if (!Row)
	{
		return;
	}

	if (State->bLoaded)
	{
		// Already loaded, execute right away.
		Callback(*Row);
	}
	else
	{
		// We'll execute this as soon as it loads.
		State->PendingCallbacks.Add(MoveTemp(Callback));
	}
}

UNinjaCombatAim* UNinjaCombatFirearmComponent::GetAim() const
{
	return Aim;
}

UNinjaCombatAimAssist* UNinjaCombatFirearmComponent::GetAimAssist() const
{
	return AimAssist;
}

void UNinjaCombatFirearmComponent::UpdateAimIntentFromProvider()
{
	// Only the locally controlled owner is allowed to define aim intent.
	if (!WeaponOwnerIsLocallyControlled())
	{
		return;
	}
	
	FCombatFirearmAimIntent NewIntent;
	const bool bProviderHasAim = QueryAimIntent(NewIntent);

	// If provider did not supply aim, clear intent.
	if (!bProviderHasAim)
	{
		NewIntent = FCombatFirearmAimIntent();
	}
	
	// Apply the delta filter, based on our current properties.
	if (!ShouldUpdateAimIntent(NewIntent))
	{
		return;
	}
	
	LastSentAimIntent = NewIntent;
	SetAimIntent(NewIntent);
}

void UNinjaCombatFirearmComponent::SetAimIntent(const FCombatFirearmAimIntent& NewIntent)
{
	if (WeaponOwnerHasAuthority())
	{
		AimIntent = NewIntent;	
		return;
	}
	
	if (WeaponOwnerIsLocallyControlled())
	{
		AimIntent = NewIntent;
		Server_SetAimIntent(NewIntent);
	}
}

UAbilitySystemComponent* UNinjaCombatFirearmComponent::ResolveAbilitySystemComponent() const
{
	// First, try the owner directly. This would be the case if the owner is both the combatant
	// and also has a weapon attached (like a Paragon character, for example).
	//
	if (const IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(GetOwner()))
	{
		return Interface->GetAbilitySystemComponent();
	}

	// Next, see if the owner has an instigator that is able to provide an Ability Component.
	// Most likely the case for weapons instantiated by the Combat Weapon Manager.
	//
	if (const APawn* Pawn = GetOwner()->GetInstigator())
	{
		if (const IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(Pawn))
		{
			return Interface->GetAbilitySystemComponent();
		}
	}

	// Otherwise, let's see if we are attached to an actor that has an Ability System Component.
	// This might be the case for other inventory/custom systems that we don't have awareness.
	//
	AActor* Parent = GetOwner()->GetAttachParentActor();
	while (Parent)
	{
		if (const IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(Parent))
		{
			return Interface->GetAbilitySystemComponent();
		}
		Parent = Parent->GetAttachParentActor();
	}

	return nullptr;
}

void UNinjaCombatFirearmComponent::OnRep_FirearmRepData()
{
	HandleFiringIntentChanged();
}

void UNinjaCombatFirearmComponent::HandleFiringIntentChanged()
{
	if (bHandlingFireIntent)
	{
		return;
	}

	TGuardValue<bool> Guard(bHandlingFireIntent, true);
	
	ManageFiringIntent();
	EvaluateAmmoReconciliation();
	OnFirearmRepDataChanged.Broadcast();
}

void UNinjaCombatFirearmComponent::OnRep_AmmoRepData()
{
	const uint8 NewSequenceId = AmmoRepData.GetAmmoSequenceId();
	if (NewSequenceId == LastAmmoSequenceId && !bAmmoPredictionDirty)
	{
		return;
	}

	const int32 OldPredicted = PredictedAmmo;
	LastAmmoSequenceId = NewSequenceId;

	if (AmmoRepData.GetAmmo() > OldPredicted)
	{
		ResetAmmoPredictionBaseline();
		return;
	}

	if (!bAmmoPredictionInitialized)
	{
		ResetAmmoPredictionBaseline();
		return;
	}

	bAmmoPredictionDirty = true;
	EvaluateAmmoReconciliation();
}

void UNinjaCombatFirearmComponent::ManageFiringIntent()
{
	if (!bRegisteredFireIntent && FirearmRepData.WantsToFire())
	{
		TryActivateShootAbility();	
		bRegisteredFireIntent = true;
	}
	else if (bRegisteredFireIntent && !FirearmRepData.WantsToFire())
	{
		bRegisteredFireIntent = false;
	}
}

void UNinjaCombatFirearmComponent::ConsumeAmmoForShot()
{
	if (WeaponOwnerHasAuthority())
	{
		if (AmmoRepData.ConsumeAmmo())
		{
			// Always keep the local value fresh, even for server. Ammo is never dirty on server. 
			SetPredictedAmmo(AmmoRepData.GetAmmo(), true);
		}
	}
	else if (WeaponOwnerIsLocallyControlled())
	{
		if (PredictedAmmo > 0)
		{
			// Reduce predicted ammo locally. Mark that we are predicting local ammo.
			SetPredictedAmmo(PredictedAmmo - 1);
		}
	}
}

void UNinjaCombatFirearmComponent::EvaluateAmmoReconciliation()
{
	if (!bAmmoPredictionDirty)
	{
		return;
	}

	switch (AmmoReconciliationStrategy)
	{
		case EAmmoReconciliationStrategy::PerShot:
		{
			ReconcileAmmo();
			break;	
		}
		case EAmmoReconciliationStrategy::OverTime:
		{
			if (IsAmmoReconciliationWindowElapsed())
			{
				ReconcileAmmo();
			}
			break;
		}
		case EAmmoReconciliationStrategy::CeaseFire:
		{
			if (!WantsToFire())
			{
				ReconcileAmmo();
			}
			break;	
		}
	}
}

bool UNinjaCombatFirearmComponent::MarkReloadStarted()
{
	if (bIsReloading)
	{
		return false;
	}

	FCombatFirearmReloadPlan NewPlan; 
	if (!BuildReloadPlan(NewPlan))
	{
		return false;
	}
		
	CurrentPlan = NewPlan;
	if (CurrentPlan.TotalLoopsPlanned <= 0)
	{
		return false;
	}

	RemainingLoops = CurrentPlan.TotalLoopsPlanned;
	bIsReloading = true;

	return true;
}

void UNinjaCombatFirearmComponent::HandleReloadLoopTick()
{
	if (!bIsReloading || RemainingLoops <= 0)
	{
		return;
	}

	if (WeaponOwnerHasAuthority())
	{
		const int32 AmmoPerLoop = CurrentPlan.TotalAmmoToGrant / CurrentPlan.TotalLoopsPlanned;
		GrantAmmo(AmmoPerLoop);
	}

	--RemainingLoops;
	if (RemainingLoops <= 0)
	{
		bIsReloading = false;
		OnReloadCompleted.Broadcast();
	}
}

void UNinjaCombatFirearmComponent::GrantAmmo(const int32 Amount)
{
	UActorComponent* AmmoStorageComponent = GetAmmoStorageComponent();
	if (Amount <= 0 || !IsValid(AmmoStorageComponent))
	{
		return;
	}

	const FGameplayTagQuery AmmoQuery = GetAmmoQuery();
	const int32 Taken = ICombatAmmoStorageInterface::Execute_TakeAmmo(AmmoStorageComponent, AmmoQuery, Amount);
	if (Taken > 0)
	{
		const int32 NewAmmo = GetCurrentAmmo() + Taken;
		SetAuthoritativeAmmo(NewAmmo);
	}
}

void UNinjaCombatFirearmComponent::CancelReload()
{
	bIsReloading = false;
	RemainingLoops = 0;
}

void UNinjaCombatFirearmComponent::ReconcileAmmo()
{
	SetPredictedAmmo(AmmoRepData.GetAmmo(), true);
	LastAmmoReconciliationTime = GetWorld()->GetTimeSeconds();
	bAmmoPredictionDirty = false;
}

bool UNinjaCombatFirearmComponent::IsAmmoReconciliationWindowElapsed() const
{
	if (!GetWorld())
	{
		return false;
	}

	const float Now = GetWorld()->GetTimeSeconds();
	return Now - LastAmmoReconciliationTime >= AmmoReconciliationWindow;
}

void UNinjaCombatFirearmComponent::ResetAmmoPredictionBaseline()
{
	PredictedAmmo = AmmoRepData.GetAmmo();
	bAmmoPredictionDirty = false;
	bAmmoPredictionInitialized = true;
	LastAmmoReconciliationTime = GetWorld()->GetTimeSeconds();
}

bool UNinjaCombatFirearmComponent::QueryAimIntent(FCombatFirearmAimIntent& OutAimIntent) const
{
	const AActor* OwnerActor = GetOwner();
	if (!IsValid(OwnerActor))
	{
		return false;
	}
	
	const AController* WeaponOwnerController = nullptr;
	
	// First, check if this component is set to a pawn already (probably a full character setup).
	// Otherwise, try retrieving the desired controller via the Weapon Interface, providing an owner.
	//
	if (OwnerActor->IsA<APawn>())
	{
		const APawn* WeaponOwnerPawn = Cast<APawn>(OwnerActor);
		WeaponOwnerController = WeaponOwnerPawn->GetController();
	}
	else if (OwnerActor->Implements<UCombatWeaponInterface>())
	{
		const APawn* WeaponOwnerPawn = Cast<APawn>(ICombatWeaponInterface::Execute_GetWeaponOwner(GetOwner()));
		if (IsValid(WeaponOwnerPawn))
		{
			WeaponOwnerController = WeaponOwnerPawn->GetController();
		}
	}
	
	if (!IsValid(WeaponOwnerController) || !WeaponOwnerController->Implements<UCombatAimIntentProviderInterface>())
	{
		return false;
	}
	
	return ICombatAimIntentProviderInterface::Execute_GetAimIntent(WeaponOwnerController, this, OutAimIntent);
}

bool UNinjaCombatFirearmComponent::ShouldUpdateAimIntent(const FCombatFirearmAimIntent& NewIntent) const
{
	if (!LastSentAimIntent.AimDirection.IsNormalized() || !NewIntent.AimDirection.IsNormalized())
	{
		// Both vectors must always be normalized for calculation.
		return true;
	}
	
	const float Dot = FVector::DotProduct(LastSentAimIntent.AimDirection,NewIntent.AimDirection);
	if (Dot < AimDirectionDotThreshold)
	{
		// The angle has changed in a meaningful way.
		return true;
	}

	if (NewIntent.AimMode == EFirearmAimMode::Mouse)
	{
		const float CursorDeltaThresholdSq = FMath::Square(CursorDeltaThreshold);
		if (FVector::DistSquared(LastSentAimIntent.CursorWorldPoint, NewIntent.CursorWorldPoint) > CursorDeltaThresholdSq)
		{
			// The mouse cursor is far enough to be considered different.
			return true;
		}
	}

	if (LastSentAimIntent.AimMode != NewIntent.AimMode)
	{
		// The aiming mode changed so we should recalculate.
		return true;
	}

	return false;
}

void UNinjaCombatFirearmComponent::RecomputeAimDotThreshold()
{
	// Caches the cosine that we'll use for aim intent comparisons.
	AimDirectionDotThreshold = FMath::Cos(FMath::DegreesToRadians(AimDirectionDegreesThreshold));
}

bool UNinjaCombatFirearmComponent::TryActivateShootAbility()
{
	UAbilitySystemComponent* AbilityComponent = ResolveAbilitySystemComponent();
	if (!IsValid(AbilityComponent))
	{
		return false;
	}
	
	UE_LOG(LogNinjaCombatFirearmComponent, Log, TEXT("Activating Shoot Ability: [ Authority=%s | Local=%s | NetMode=%d ]"), 
		WeaponOwnerHasAuthority() ? TEXT("true") : TEXT("false"),
		WeaponOwnerIsLocallyControlled() ? TEXT("true") : TEXT("false"),
		static_cast<int32>(GetNetMode()));
	
	if (AbilityActivationMode == EShootAbilityActivationMode::AbilityTags)
	{
		if (ensure(ShootAbilityTags.IsValid()))
		{
			AbilityComponent->TryActivateAbilitiesByTag(ShootAbilityTags);
			return true;
		}
	}
	else if (AbilityActivationMode == EShootAbilityActivationMode::GameplayEvent)
	{
		if (ensure(ShootAbilityEventTag.IsValid()))
		{
			FGameplayEventData Payload = FGameplayEventData();
			Payload.EventTag = ShootAbilityEventTag;
			Payload.OptionalObject = this;
			Payload.Instigator = GetOwner();
			AbilityComponent->HandleGameplayEvent(ShootAbilityEventTag, &Payload);
			return true;
		}
	}

	return false;
}

void UNinjaCombatFirearmComponent::TryCancelShootAbility()
{
	UAbilitySystemComponent* AbilityComponent = ResolveAbilitySystemComponent();
	if (IsValid(AbilityComponent) && ensure(ShootAbilityTags.IsValid()))
	{
		AbilityComponent->CancelAbilities(&ShootAbilityTags);
	}
}

void UNinjaCombatFirearmComponent::NotifyShootAbilityEnded()
{
	bRegisteredFireIntent = false;
}

void UNinjaCombatFirearmComponent::SetPredictedAmmo(const int32 NewAmmo, const bool bIsAuthoritative)
{
	if (PredictedAmmo == NewAmmo || NewAmmo < 0)
	{
		return;
	}

	PredictedAmmo = FMath::Clamp(NewAmmo, 0, GetAmmoLimit());
	bAmmoPredictionDirty = !bIsAuthoritative;

	OnAmmoChanged.Broadcast();

	if (PredictedAmmo == 0 && WantsToFire())
	{
		TryCeaseFire();
		bRegisteredFireIntent = false;
	}
}

void UNinjaCombatFirearmComponent::SetAuthoritativeAmmo(const int32 Ammo)
{
	const int32 AmmoLimit = GetAmmoLimit();
	if (AmmoLimit <= 0)
	{
		AmmoRepData.SetAmmo(0);
		LastAmmoSequenceId = AmmoRepData.GetAmmoSequenceId();
		SetPredictedAmmo(0, true);
		return;
	}

	const int32 ClampedAmmo = FMath::Clamp(Ammo, 0, AmmoLimit);
	const uint16 ConvertedClampedAmmo = static_cast<uint16>(ClampedAmmo);

	AmmoRepData.SetAmmo(ConvertedClampedAmmo);
	LastAmmoSequenceId = AmmoRepData.GetAmmoSequenceId();

	SetPredictedAmmo(ConvertedClampedAmmo, true);
}

int32 UNinjaCombatFirearmComponent::GetAuthoritativeAmmo() const
{
	// Server is always authoritative when available.
	if (WeaponOwnerHasAuthority())
	{
		return AmmoRepData.GetAmmo();
	}

	// Otherwise return best local truth.
	return PredictedAmmo;
}

FGameplayCueParameters UNinjaCombatFirearmComponent::CreateCueParameters(const FGameplayTag& CueTag, const UAbilitySystemComponent* AbilityComponent) const
{
	FGameplayCueParameters Params;
	Params.OriginalTag = CueTag;
	Params.SourceObject = this;
	Params.EffectCauser = GetOwner();
	Params.Instigator = AbilityComponent->GetAvatarActor();
	Params.AggregatedSourceTags = AbilityComponent->GetOwnedGameplayTags();
	return Params;
}

void UNinjaCombatFirearmComponent::Server_SetFireIntent_Implementation(const bool bNewFireIntent)
{
	FirearmRepData.SetWantsToFire(bNewFireIntent);
	HandleFiringIntentChanged();
}

bool UNinjaCombatFirearmComponent::Server_SetFireIntent_Validate(const bool bNewFireIntent)
{
	return true;
}

void UNinjaCombatFirearmComponent::Server_SetAimIntent_Implementation(const FCombatFirearmAimIntent& NewIntent)
{
	AimIntent = NewIntent;
}

#if WITH_EDITOR
void UNinjaCombatFirearmComponent::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	const FName AimDirectionDegreesPropName = GET_MEMBER_NAME_CHECKED(ThisClass, AimDirectionDegreesThreshold);
	if (PropertyChangedEvent.GetPropertyName() == AimDirectionDegreesPropName)
	{
		RecomputeAimDotThreshold();	
	}
	
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif
