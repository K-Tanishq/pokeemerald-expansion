#ifndef GUARD_STARTER_OWNERSHIP_H
#define GUARD_STARTER_OWNERSHIP_H

#include "gba/types.h"
#include "constants/items.h"
#include "constants/species.h"

enum StarterOwnershipSystem
{
    STARTER_SYSTEM_UNKNOWN = 0,
    STARTER_SYSTEM_NEW_SINNOH,
    STARTER_SYSTEM_LEGACY_HOENN,
};

enum StarterLine
{
    STARTER_LINE_NONE = 0,
    STARTER_LINE_TURTWIG,
    STARTER_LINE_CHIMCHAR,
    STARTER_LINE_PIPLUP,
};

enum StarterOwnershipSystem StarterOwnership_GetSystem(void);
bool32 StarterOwnership_IsNewSystem(void);
enum StarterLine StarterOwnership_GetLineForStarter(u16 starterMon);
enum StarterLine StarterOwnership_GetLineForSpecies(enum Species species);
enum StarterLine StarterOwnership_GetLineForRelic(enum Item item);
// The line selected by the player's Sinnoh starter. Relic-owned lines are queried with OwnsLine.
enum StarterLine StarterOwnership_GetOwnedLine(void);
bool32 StarterOwnership_OwnsLine(enum StarterLine line);
bool32 StarterOwnership_IsOwnedSpecies(enum Species species);
enum Species StarterOwnership_GetStarterSpecies(u16 starterMon);
enum Species StarterOwnership_GetOwnedStarterSpecies(void);
enum Species StarterOwnership_GetBaseStarterSpecies(void);
enum Species StarterOwnership_GetLegacyStarterSpecies(void);
void StarterOwnership_SetNewSystemMarker(void);

#endif // GUARD_STARTER_OWNERSHIP_H
