// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"

NINJACOMBATCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogNinjaCombat, Log, All);
NINJACOMBATCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogNinjaCombatActorPool, Log, All);
NINJACOMBATCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogNinjaCombatCombo, Log, All);
NINJACOMBATCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogNinjaCombatFirearm, Log, All);
NINJACOMBATCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogNinjaCombatKnockDown, Log, All);
NINJACOMBATCORE_API DECLARE_LOG_CATEGORY_EXTERN(LogNinjaCombatMeleeScan, Log, All);

/**
 * Creates appropriate messages for the generic Combat category.
 * 
 * @param Verbosity		Verbosity level of this message. See ELogVerbosity.
 * @param Message		Message string literal.
 */
#define COMBAT_LOG(Verbosity, Message) \
UE_LOG(LogNinjaCombat, Verbosity, TEXT("%s: %s"), *(GetClass()->GetName() + "::" + __FUNCTION__), TEXT(Message));

/**
 * Creates appropriate messages for the Combat category, with format arguments.
 * 
 * @param Verbosity		Verbosity level of this message. See ELogVerbosity.
 * @param Format		Format string literal in the style of printf.
 * @param Args			Comma-separated arguments used to format the message.
 */
#define COMBAT_LOG_ARGS(Verbosity, Format, ...) \
UE_LOG(LogNinjaCombat, Verbosity, TEXT("%s: %s"), *(GetClass()->GetName() + "::" + __FUNCTION__), *FString::Printf(TEXT(Format), ##__VA_ARGS__));

/**
 * Creates appropriate messages for the Combat Combo category, with format arguments.
 * 
 * @param Verbosity		Verbosity level of this message. See ELogVerbosity.
 * @param Format		Format string literal in the style of printf.
 * @param Args			Comma-separated arguments used to format the message.
 */
#define COMBAT_LOG_COMBO(Verbosity, Format, ...) \
UE_LOG(LogNinjaCombatCombo, Verbosity, TEXT("%s: %s"), *(GetClass()->GetName() + "::" + __FUNCTION__), *FString::Printf(TEXT(Format), ##__VA_ARGS__));

/**
 * Creates appropriate messages for the Combat Firearm category, with format arguments.
 * 
 * @param Verbosity		Verbosity level of this message. See ELogVerbosity.
 * @param Format		Format string literal in the style of printf.
 * @param Args			Comma-separated arguments used to format the message.
 */
#define COMBAT_LOG_FIREARM(Verbosity, Format, ...) \
UE_LOG(LogNinjaCombatFirearm, Verbosity, TEXT("%s: %s"), *(GetClass()->GetName() + "::" + __FUNCTION__), *FString::Printf(TEXT(Format), ##__VA_ARGS__));

/**
 * Creates appropriate messages for the Combat category, with format arguments.
 * Meant to be in static contexts, with access to the StaticClass method.
 * 
 * @param Verbosity		Verbosity level of this message. See ELogVerbosity.
 * @param Format		Format string literal in the style of printf.
 * @param Args			Comma-separated arguments used to format the message.
 */
#define COMBAT_LOG_STATIC(Verbosity, Format, ...) \
UE_LOG(LogNinjaCombat, Verbosity, TEXT("%s: %s"), *(StaticClass()->GetName() + "::" + __FUNCTION__), *FString::Printf(TEXT(Format), ##__VA_ARGS__));