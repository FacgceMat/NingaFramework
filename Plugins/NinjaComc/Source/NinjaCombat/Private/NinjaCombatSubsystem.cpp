// Ninja Bear Studio Inc., all rights reserved.
#include "NinjaCombatSubsystem.h"

#include "AbilitySystemGlobals.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"

void UNinjaCombatSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	UAbilitySystemGlobals::Get().InitGlobalData();

	InitializeStream();
}

UNinjaCombatSubsystem& UNinjaCombatSubsystem::Get(const UObject* WorldContextObject)
{
	const UWorld* World = GEngine->GetWorldFromContextObject(WorldContextObject, EGetWorldErrorMode::Assert);
	check(World);
	
	UNinjaCombatSubsystem* Subsystem = UGameInstance::GetSubsystem<UNinjaCombatSubsystem>(World->GetGameInstance());
	ensureAlwaysMsgf(Subsystem, TEXT("UNinjaCombatSubsystem was not available for %s."), *GetNameSafe(World));

	return *Subsystem;
}

void UNinjaCombatSubsystem::InitializeStream()
{
	RandomStream = FRandomStream();
	RandomStream.Initialize(FDateTime::Now().ToUnixTimestamp());
}

float UNinjaCombatSubsystem::GetRandomFloatInRange(const float Min, const float Max) const
{
	return RandomStream.FRandRange(Min, Max);	
}