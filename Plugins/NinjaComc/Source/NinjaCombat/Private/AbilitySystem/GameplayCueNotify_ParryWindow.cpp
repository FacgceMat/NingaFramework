// Ninja Bear Studio Inc., all rights reserved.
#include "AbilitySystem/GameplayCueNotify_ParryWindow.h"

#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NinjaCombatFunctionLibrary.h"
#include "NinjaCombatLog.h"
#include "NinjaCombatTags.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

UGameplayCueNotify_ParryWindow::UGameplayCueNotify_ParryWindow()
{
	GameplayCueTag = Tag_GameplayCue_Combat_Parry_Window;
	SocketName = "sParryNotify";
}

void UGameplayCueNotify_ParryWindow::HandleGameplayCue(AActor* MyTarget, const EGameplayCueEvent::Type EventType,
	const FGameplayCueParameters& Parameters)
{
	Super::HandleGameplayCue(MyTarget, EventType, Parameters);

	if (IsValid(MyTarget))
	{
		HandleParryWindow(MyTarget, Parameters);	
	}
}

void UGameplayCueNotify_ParryWindow::HandleParryWindow_Implementation(AActor* MyTarget, const FGameplayCueParameters& Parameters) const
{
	USkeletalMeshComponent* CombatMesh = UNinjaCombatFunctionLibrary::GetCombatMesh(MyTarget);
	if (!IsValid(CombatMesh))
	{
		COMBAT_LOG_ARGS(Warning, "No Combat Mesh found for %s.", *GetNameSafe(MyTarget));
		return;
	}

	if (!CombatMesh->DoesSocketExist(SocketName))
	{
		COMBAT_LOG_ARGS(Warning, "Combat Mesh does not have socket %s.", *SocketName.ToString());
		return;
	}
	
	PlayParticles(CombatMesh);
	PlaySound(CombatMesh);
}

void UGameplayCueNotify_ParryWindow::PlayParticles(USkeletalMeshComponent* CombatMesh) const
{
	if (IsValid(Particles))
	{
		UNiagaraFunctionLibrary::SpawnSystemAttached(Particles, CombatMesh, SocketName, FVector::ZeroVector,
			FRotator::ZeroRotator, EAttachLocation::SnapToTarget, true);	
	}
}

void UGameplayCueNotify_ParryWindow::PlaySound(USkeletalMeshComponent* CombatMesh) const
{
	if (IsValid(Sound))
	{
		const UWorld* MyWorld = GetWorld();
		const FVector Location = CombatMesh->GetSocketLocation(SocketName);
		UGameplayStatics::PlaySoundAtLocation(MyWorld, Sound, Location, FRotator::ZeroRotator);
	}
}