// Ninja Bear Studio Inc., all rights reserved.
#include "NinjaCombatSettings.h"

#include "AbilitySystem/Effects/CombatEffect_Mitigation.h"
#include "AbilitySystem/Proxies/NinjaCombatAbilityActorInfoProxy.h"
#include "AbilitySystem/Proxies/NinjaCombatEffectContextProxy.h"
#include "GameFramework/NinjaCombatMeleeScan.h"
#include "GameFramework/NinjaCombatProjectileRequest.h"
#include "GameFramework/NinjaCombatMarkerActor.h"

UNinjaCombatSettings::UNinjaCombatSettings()
{
	bEnableMotionWarpingByDefault = true;
	ActorInfoProxyClass = UNinjaCombatAbilityActorInfoProxy::StaticClass();
	EffectContextProxyClass = UNinjaCombatEffectContextProxy::StaticClass();
	
	bShouldAcquireNextTargetsAutomatically = false;
	bShouldLockOnTargetsFromMeleeAttacks = false;
	DefaultTargetLockActorClass = ANinjaCombatMarkerActor::StaticClass();

	MeleeScanChannels.Add(ECC_Pawn);
	MeleeScanChannels.Add(ECC_Destructible);
	
	MeleeScanClass = UNinjaCombatMeleeScan::StaticClass();
	MeleeScanDebugDuration = 2.f;

	ProjectileSocketName = TEXT("sProjectile");
	ProjectileChannel = ECC_Visibility;
	ProjectileRequestClass = UNinjaCombatProjectileRequest::StaticClass();
	
	MitigationEffectClass = UCombatEffect_Mitigation::StaticClass();
	DamageRegistrySize = 10;
}

const ICombatActorInfoProxyInterface* UNinjaCombatSettings::GetDefaultActorInfoProxy() const
{
	return GetProxy<ICombatActorInfoProxyInterface>(ActorInfoProxyClass);
}

const ICombatEffectContextProxyInterface* UNinjaCombatSettings::GetDefaultEffectContextProxy() const
{
	return GetProxy<ICombatEffectContextProxyInterface>(EffectContextProxyClass);
}
