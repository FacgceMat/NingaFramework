// Ninja Bear Studio Inc., all rights reserved.
#include "GameFramework/NinjaCombatWeaponActor.h"

#include "NiagaraComponent.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatTags.h"
#include "Camera/CameraShakeBase.h"
#include "Components/AudioComponent.h"
#include "Components/MeshComponent.h"
#include "Components/NinjaCombatWeaponCosmeticsComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Runtime/Launch/Resources/Version.h"
#include "Sound/SoundBase.h"
#include "Types/FCombatImpactCosmeticsTableRow.h"

FName ANinjaCombatWeaponActor::SceneRootName = TEXT("WeaponRoot");
FName ANinjaCombatWeaponActor::WeaponCosmeticsName = TEXT("WeaponCosmetics");

ANinjaCombatWeaponActor::ANinjaCombatWeaponActor(const FObjectInitializer& ObjectInitializer) : Super(ObjectInitializer)
{
	bReplicates = true;
	NetPriority = 2.f;

#if ENGINE_MINOR_VERSION < 5
	MinNetUpdateFrequency = 11.f;
	NetUpdateFrequency = 33.f;
#else
	SetMinNetUpdateFrequency(11.f);
	SetNetUpdateFrequency(33.f);
#endif

	bOverridesMeleeDamage = false;
	bOverridesPoisonConsumption = false;
	MeleeHitEffectLevel = 1.f;
	MeleeDamage = 0.f;
	PoiseConsumption = 0.f;
	PhysicalStrengthOnMeleeHit = 1000.f;
	WeaponTags = FGameplayTagContainer::EmptyContainer;

	USceneComponent* WeaponRoot = CreateOptionalDefaultSubobject<USceneComponent>("WeaponRoot");
	SetRootComponent(WeaponRoot);

	MeleeTrails = CreateDefaultSubobject<UNiagaraComponent>("MeleeTrails");
	MeleeTrails->ComponentTags.Add(Tag_Combat_Component_WeaponTrail.GetTag().GetTagName());
	MeleeTrails->SetAutoActivate(false);
	MeleeTrails->SetupAttachment(GetRootComponent());

	ImpactTrails = CreateDefaultSubobject<UNiagaraComponent>("ImpactTrails");
	ImpactTrails->ComponentTags.Add(Tag_Combat_Component_ImpactTrail.GetTag().GetTagName());
	ImpactTrails->SetAutoActivate(false);
	ImpactTrails->SetupAttachment(GetRootComponent());
	
	MeleeAttackAudio = CreateDefaultSubobject<UAudioComponent>("MeleeAttackAudio");
	MeleeAttackAudio->SetAutoActivate(false);
	MeleeAttackAudio->SetupAttachment(GetRootComponent());

	MeleeImpactHitAudio = CreateDefaultSubobject<UAudioComponent>("MeleeImpactHitAudio");
	MeleeImpactHitAudio->SetAutoActivate(false);
	MeleeImpactHitAudio->SetupAttachment(GetRootComponent());

	WeaponCosmetics = CreateDefaultSubobject<UNinjaCombatCosmeticsComponent>(WeaponCosmeticsName);
}

void ANinjaCombatWeaponActor::BeginPlay()
{
	Super::BeginPlay();

	const FName MeleeScanMeshTag = Tag_Combat_Component_MeleeScanSource.GetTag().GetTagName();
	MeleeScanMesh = FindComponentByTag<UMeshComponent>(MeleeScanMeshTag);
	
	const FName RangedMeshTag = Tag_Combat_Component_ProjectileSource.GetTag().GetTagName();
	ProjectileSourceMesh = FindComponentByTag<UMeshComponent>(RangedMeshTag);

	if (IsValid(MeleeImpactHitAudio))
	{
		MeleeImpactHitAudio->OnAudioFinished.AddUniqueDynamic(this, &ThisClass::OnImpactHitAudioFinished);
	}
}

void ANinjaCombatWeaponActor::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ThisClass, WeaponTags);
}

AActor* ANinjaCombatWeaponActor::GetWeaponOwner_Implementation() const
{
	return GetAttachParentActor();
}

FGameplayTagContainer ANinjaCombatWeaponActor::GetWeaponTags_Implementation() const
{
	return WeaponTags;
}

UMeshComponent* ANinjaCombatWeaponActor::GetMeleeMesh_Implementation() const
{
	return MeleeScanMesh;
}

TSubclassOf<UGameplayEffect> ANinjaCombatWeaponActor::GetHitEffectClass_Implementation() const
{
	return MeleeHitEffectClass;
}

TArray<UNiagaraComponent*> ANinjaCombatWeaponActor::GetAttackTrails_Implementation() const
{
	TArray<UNiagaraComponent*> Trails;
	Trails.Add(MeleeTrails);
	return Trails;
}

bool ANinjaCombatWeaponActor::GetDamage_Implementation(float& OutDamage) const
{
	OutDamage = MeleeDamage;
	return bOverridesMeleeDamage;
}

bool ANinjaCombatWeaponActor::GetPoiseConsumption_Implementation(float& OutPoiseConsumption) const
{
	OutPoiseConsumption = PoiseConsumption;
	return bOverridesPoisonConsumption;
}

float ANinjaCombatWeaponActor::GetHitEffectLevel_Implementation() const
{
	return MeleeHitEffectLevel;
}

FCombatMeleeTrailsCosmetics ANinjaCombatWeaponActor::GetMeleeTrailParameters_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const
{
	FCombatMeleeTrailsCosmetics Parameters;
	Parameters.Source = this;
	Parameters.AudioComponent = MeleeAttackAudio;
	Parameters.MeleeTrailComponents = Execute_GetAttackTrails(this);
	Parameters.SourceTags = SourceTags;
	Parameters.TargetTags = TargetTags;
	return Parameters;
}

void ANinjaCombatWeaponActor::StartMeleeTrailsCosmetics_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags)
{
	const FCombatMeleeTrailsCosmetics Parameters = GetMeleeTrailParameters(SourceTags, TargetTags);
	WeaponCosmetics->StartMeleeScanCosmetics(Parameters);
}

void ANinjaCombatWeaponActor::StopMeleeTrailsCosmetics_Implementation(const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags)
{
	WeaponCosmetics->StopMeleeScanCosmetics();
}

UMeshComponent* ANinjaCombatWeaponActor::GetProjectileSourceMesh_Implementation(FName SocketName) const
{
	return ProjectileSourceMesh;
}

bool ANinjaCombatWeaponActor::GetProjectileClass_Implementation(TSubclassOf<AActor>& OutProjectileClass) const
{
	if (IsValid(ProjectileClass))
	{
		OutProjectileClass = ProjectileClass;
		return true;
	}

	return false;
}

void ANinjaCombatWeaponActor::HandleMeleeDamageCosmetics_Implementation(const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const
{
	TSoftObjectPtr<UNiagaraSystem> ImpactParticles;
	TSoftObjectPtr<UNiagaraSystem> TrailParticles;
	TSoftObjectPtr<USoundBase> Sound;
	TSoftClassPtr<UCameraShakeBase> CameraShake;

	bool bHasOverride = false;
	if (IsValid(SurfaceImpactTable) && HitResult.PhysMaterial.IsValid())
	{
		const UPhysicalMaterial* PhysMat = HitResult.PhysMaterial.Get();
		const FName SurfaceName = PhysMat->GetFName();

		const FCombatImpactCosmeticsTableRow* Row = SurfaceImpactTable->FindRow<FCombatImpactCosmeticsTableRow>(SurfaceName, TEXT("MeleeSurface"));
		if (Row)
		{
			ImpactParticles = Row->Particles;
			TrailParticles = Row->Trail;
			Sound = Row->Sound;
			CameraShake = Row->CameraShake;
			bHasOverride = true;
		}
	}

	if (!bHasOverride)
	{
		ImpactParticles = SelectMeleeImpactParticles(HitResult, SourceTags, TargetTags);
		TrailParticles = SelectMeleeImpactTrailParticles(HitResult, SourceTags, TargetTags);
		Sound = SelectMeleeImpactSound(HitResult, SourceTags, TargetTags);
		CameraShake = SelectMeleeImpactCameraShake(HitResult, SourceTags, TargetTags);
	}
	
	FCombatImpactCosmetics CosmeticsParameters;
	CosmeticsParameters.Source = this;
	CosmeticsParameters.Instigator = Cast<APawn>(Execute_GetWeaponOwner(this));
	CosmeticsParameters.HitResult = HitResult;
	CosmeticsParameters.SourceTags = SourceTags;
	CosmeticsParameters.TargetTags = TargetTags;
	CosmeticsParameters.ImpactParticles = ImpactParticles;
	CosmeticsParameters.TrailParticles = TrailParticles;
	CosmeticsParameters.Sound = Sound;
	CosmeticsParameters.CameraShake = CameraShake;
	CosmeticsParameters.NiagaraComponent = nullptr;
	CosmeticsParameters.ImpactTrailComponent = ImpactTrails;
	CosmeticsParameters.AudioComponent = MeleeImpactHitAudio;
	WeaponCosmetics->HandleImpactDamageCosmetics(CosmeticsParameters);
}

TSoftObjectPtr<UNiagaraSystem> ANinjaCombatWeaponActor::SelectMeleeImpactParticles_Implementation(
	const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const
{
	return MeleeImpactParticles;
}

TSoftObjectPtr<UNiagaraSystem> ANinjaCombatWeaponActor::SelectMeleeImpactTrailParticles_Implementation(
	const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const
{
	return MeleeImpactTrailParticles;
}

TSoftObjectPtr<USoundBase> ANinjaCombatWeaponActor::SelectMeleeImpactSound_Implementation(const FHitResult& HitResult,
	const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const
{
	return MeleeImpactSound;
}

TSoftClassPtr<UCameraShakeBase> ANinjaCombatWeaponActor::SelectMeleeImpactCameraShake_Implementation(
	const FHitResult& HitResult, const FGameplayTagContainer& SourceTags, const FGameplayTagContainer& TargetTags) const
{
	return MeleeImpactShake;
}

// ReSharper disable once CppMemberFunctionMayBeConst
void ANinjaCombatWeaponActor::OnImpactHitAudioFinished()
{
	MeleeImpactHitAudio->SetUsingAbsoluteLocation(true);
	MeleeImpactHitAudio->SetWorldLocation(GetRootComponent()->GetComponentLocation());
}
