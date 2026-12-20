#include "global.h"
#include "starter_ownership.h"
#include "event_data.h"
#include "pokemon.h"
#include "starter_choose.h"
#include "constants/flags.h"
#include "constants/vars.h"

#if !IS_FRLG
static enum Species GetHoennStarterSpecies(u16 starterMon)
{
    switch (starterMon)
    {
    case 0:
        return SPECIES_TREECKO;
    case 1:
        return SPECIES_TORCHIC;
    case 2:
        return SPECIES_MUDKIP;
    default:
        return SPECIES_NONE;
    }
}
#endif

enum StarterOwnershipSystem StarterOwnership_GetSystem(void)
{
#if IS_FRLG
    return STARTER_SYSTEM_UNKNOWN;
#else
    u16 starterMon = VarGet(VAR_STARTER_MON);

    if (FlagGet(FLAG_SYSTEM_NEW_SINNOH))
    {
        if (starterMon < 3)
            return STARTER_SYSTEM_NEW_SINNOH;
        return STARTER_SYSTEM_UNKNOWN;
    }

    if (starterMon < 3
     && (FlagGet(FLAG_SYS_POKEMON_GET) || CalculatePlayerPartyCount() > 0))
        return STARTER_SYSTEM_LEGACY_HOENN;

    return STARTER_SYSTEM_UNKNOWN;
#endif
}

bool32 StarterOwnership_IsNewSystem(void)
{
    return StarterOwnership_GetSystem() == STARTER_SYSTEM_NEW_SINNOH;
}

enum StarterLine StarterOwnership_GetLineForStarter(u16 starterMon)
{
    switch (starterMon)
    {
    case 0:
        return STARTER_LINE_TURTWIG;
    case 1:
        return STARTER_LINE_CHIMCHAR;
    case 2:
        return STARTER_LINE_PIPLUP;
    default:
        return STARTER_LINE_NONE;
    }
}

enum StarterLine StarterOwnership_GetLineForSpecies(enum Species species)
{
    if (species == SPECIES_NONE || species >= NUM_SPECIES)
        return STARTER_LINE_NONE;

    switch (GetBaseSpecies(species))
    {
    case SPECIES_TURTWIG:
    case SPECIES_GROTLE:
    case SPECIES_TORTERRA:
        return STARTER_LINE_TURTWIG;
    case SPECIES_CHIMCHAR:
    case SPECIES_MONFERNO:
    case SPECIES_INFERNAPE:
        return STARTER_LINE_CHIMCHAR;
    case SPECIES_PIPLUP:
    case SPECIES_PRINPLUP:
    case SPECIES_EMPOLEON:
        return STARTER_LINE_PIPLUP;
    default:
        return STARTER_LINE_NONE;
    }
}

enum StarterLine StarterOwnership_GetOwnedLine(void)
{
    if (StarterOwnership_GetSystem() != STARTER_SYSTEM_NEW_SINNOH)
        return STARTER_LINE_NONE;

    return StarterOwnership_GetLineForStarter(VarGet(VAR_STARTER_MON));
}

bool32 StarterOwnership_IsOwnedSpecies(enum Species species)
{
    enum StarterLine ownedLine = StarterOwnership_GetOwnedLine();

    if (ownedLine == STARTER_LINE_NONE)
        return FALSE;

    return StarterOwnership_GetLineForSpecies(species) == ownedLine;
}

enum Species StarterOwnership_GetStarterSpecies(u16 starterMon)
{
#if IS_FRLG
    if (starterMon >= 3)
        return SPECIES_NONE;
    return (enum Species)GetStarterPokemon(starterMon);
#else
    switch (starterMon)
    {
    case 0:
        return SPECIES_TURTWIG;
    case 1:
        return SPECIES_CHIMCHAR;
    case 2:
        return SPECIES_PIPLUP;
    default:
        return SPECIES_NONE;
    }
#endif
}

enum Species StarterOwnership_GetOwnedStarterSpecies(void)
{
    if (StarterOwnership_GetSystem() != STARTER_SYSTEM_NEW_SINNOH)
        return SPECIES_NONE;

    return StarterOwnership_GetStarterSpecies(VarGet(VAR_STARTER_MON));
}

enum Species StarterOwnership_GetBaseStarterSpecies(void)
{
#if IS_FRLG
    return (enum Species)GetStarterPokemon(VarGet(VAR_STARTER_MON));
#else
    switch (StarterOwnership_GetSystem())
    {
    case STARTER_SYSTEM_NEW_SINNOH:
        return StarterOwnership_GetStarterSpecies(VarGet(VAR_STARTER_MON));
    case STARTER_SYSTEM_LEGACY_HOENN:
        return GetHoennStarterSpecies(VarGet(VAR_STARTER_MON));
    case STARTER_SYSTEM_UNKNOWN:
    default:
        return SPECIES_NONE;
    }
#endif
}

enum Species StarterOwnership_GetLegacyStarterSpecies(void)
{
#if IS_FRLG
    return SPECIES_NONE;
#else
    if (StarterOwnership_GetSystem() != STARTER_SYSTEM_LEGACY_HOENN)
        return SPECIES_NONE;

    return GetHoennStarterSpecies(VarGet(VAR_STARTER_MON));
#endif
}

void StarterOwnership_SetNewSystemMarker(void)
{
#if !IS_FRLG
    FlagSet(FLAG_SYSTEM_NEW_SINNOH);
#endif
}
