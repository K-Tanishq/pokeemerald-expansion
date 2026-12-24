#include "global.h"

#if !IS_FRLG

#include <string.h>

#include "phase_g_test_suite.h"
#include "event_data.h"
#include "field_specials.h"
#include "item.h"
#include "pokemon.h"
#include "script.h"
#include "starter_ownership.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/vars.h"

#define PHASE_G_PARTY_LEVEL 50

static const u16 sStarterLineSpecies[4][4] =
{
    [STARTER_LINE_TURTWIG]  = { SPECIES_TURTWIG, SPECIES_GROTLE, SPECIES_TORTERRA, SPECIES_TORTERRA_ANCESTRAL },
    [STARTER_LINE_CHIMCHAR] = { SPECIES_CHIMCHAR, SPECIES_MONFERNO, SPECIES_INFERNAPE, SPECIES_INFERNAPE_ANCESTRAL },
    [STARTER_LINE_PIPLUP]   = { SPECIES_PIPLUP, SPECIES_PRINPLUP, SPECIES_EMPOLEON, SPECIES_EMPOLEON_ANCESTRAL },
};

static const u16 sLegacyPartySpecies[3] =
{
    SPECIES_TREECKO, SPECIES_GROVYLE, SPECIES_SCEPTILE,
};

static const enum Item sRelicItems[3] =
{
    ITEM_INFERNAPE_RELIC,
    ITEM_TORTERRA_RELIC,
    ITEM_EMPOLEON_RELIC,
};

static const struct PhaseGTestConfig sPhaseGTests[PHASE_G_TEST_COUNT] =
{
    [PHASE_G_TEST_RELIC_INFERNAPE_MAP] = {
        .code = COMPOUND_STRING("A1"), .label = COMPOUND_STRING("Infernape Relic: Chimchar line"),
        .purpose = COMPOUND_STRING("Checks that an Infernape Relic in\nthe Bag adds the Chimchar line\nwhile the selected Turtwig line\nstays owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_CHIMCHAR,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_RELIC_TORTERRA_MAP] = {
        .code = COMPOUND_STRING("A2"), .label = COMPOUND_STRING("Torterra Relic: Turtwig line"),
        .purpose = COMPOUND_STRING("Checks that a Torterra Relic in\nthe Bag adds the Turtwig line\nwhile the selected Piplup line\nstays owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 2, .speciesLine = STARTER_LINE_TURTWIG,
        .item = ITEM_TORTERRA_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_TORTERRA,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_PIPLUP, .expectedMapping = STARTER_LINE_TURTWIG,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_RELIC_EMPOLEON_MAP] = {
        .code = COMPOUND_STRING("A3"), .label = COMPOUND_STRING("Empoleon Relic: Piplup line"),
        .purpose = COMPOUND_STRING("Checks that an Empoleon Relic in\nthe Bag adds the Piplup line\nwhile the selected Chimchar line\nstays owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 1, .speciesLine = STARTER_LINE_PIPLUP,
        .item = ITEM_EMPOLEON_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_EMPOLEON,
        .expectedOwnedMask = PHASE_G_OWNS_CHIMCHAR | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_CHIMCHAR, .expectedMapping = STARTER_LINE_PIPLUP,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_ORDINARY_ITEM_MAP] = {
        .code = COMPOUND_STRING("A4"), .label = COMPOUND_STRING("Ordinary item: no Relic line"),
        .purpose = COMPOUND_STRING("Checks that an ordinary item in\nthe Bag does not add any Relic\nline to the selected starter\nline ownership."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_TURTWIG,
        .item = ITEM_POTION, .bagRelicMask = 0,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_NONE,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_RELIC_INFERNAPE_OTHER_STARTER] = {
        .code = COMPOUND_STRING("B1"), .label = COMPOUND_STRING("Infernape Relic, Piplup starter"),
        .purpose = COMPOUND_STRING("Checks that an Infernape Relic\nadds the Chimchar line even when\nthe selected starter is Piplup."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 2, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE,
        .expectedOwnedMask = PHASE_G_OWNS_CHIMCHAR | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_PIPLUP, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_RELIC_TORTERRA_OTHER_STARTER] = {
        .code = COMPOUND_STRING("B2"), .label = COMPOUND_STRING("Torterra Relic, Chimchar starter"),
        .purpose = COMPOUND_STRING("Checks that a Torterra Relic\nadds the Turtwig line even when\nthe selected starter is Chimchar."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 1, .speciesLine = STARTER_LINE_TURTWIG,
        .item = ITEM_TORTERRA_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_TORTERRA,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_CHIMCHAR,
        .expectedOwnedLine = STARTER_LINE_CHIMCHAR, .expectedMapping = STARTER_LINE_TURTWIG,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_RELIC_EMPOLEON_OTHER_STARTER] = {
        .code = COMPOUND_STRING("B3"), .label = COMPOUND_STRING("Empoleon Relic, Turtwig starter"),
        .purpose = COMPOUND_STRING("Checks that an Empoleon Relic\nadds the Piplup line even when\nthe selected starter is Turtwig."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_PIPLUP,
        .item = ITEM_EMPOLEON_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_EMPOLEON,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_PIPLUP,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_TWO_RELICS] = {
        .code = COMPOUND_STRING("C1"), .label = COMPOUND_STRING("Infernape and Torterra Relics"),
        .purpose = COMPOUND_STRING("Checks that two Relics in the Bag\nadd both matching lines while\nthe selected Piplup line stays\nowned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_PIPLUP,
        .item = ITEM_INFERNAPE_RELIC,
        .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE | PHASE_G_RELIC_BAG_TORTERRA,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_CHIMCHAR,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = FALSE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_ALL_RELICS] = {
        .code = COMPOUND_STRING("C2"), .label = COMPOUND_STRING("All three Relics in Bag"),
        .purpose = COMPOUND_STRING("Checks that all three Relics in\nthe Bag make all three starter\nlines owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_PIPLUP,
        .item = ITEM_INFERNAPE_RELIC,
        .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE | PHASE_G_RELIC_BAG_TORTERRA | PHASE_G_RELIC_BAG_EMPOLEON,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_CHIMCHAR | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_EVOLUTION_INFERNAPE] = {
        .code = COMPOUND_STRING("D1"), .label = COMPOUND_STRING("Infernape Relic: Chimchar forms"),
        .purpose = COMPOUND_STRING("Checks that an Infernape Relic\nmakes every Chimchar evolution\nform count as owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_CHIMCHAR,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_EVOLUTION_TORTERRA] = {
        .code = COMPOUND_STRING("D2"), .label = COMPOUND_STRING("Torterra Relic: Turtwig forms"),
        .purpose = COMPOUND_STRING("Checks that a Torterra Relic\nmakes every Turtwig evolution\nform count as owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 2, .speciesLine = STARTER_LINE_TURTWIG,
        .item = ITEM_TORTERRA_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_TORTERRA,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_PIPLUP, .expectedMapping = STARTER_LINE_TURTWIG,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_EVOLUTION_EMPOLEON] = {
        .code = COMPOUND_STRING("D3"), .label = COMPOUND_STRING("Empoleon Relic: Piplup forms"),
        .purpose = COMPOUND_STRING("Checks that an Empoleon Relic\nmakes every Piplup evolution form\ncount as owned."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 1, .speciesLine = STARTER_LINE_PIPLUP,
        .item = ITEM_EMPOLEON_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_EMPOLEON,
        .expectedOwnedMask = PHASE_G_OWNS_CHIMCHAR | PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_CHIMCHAR, .expectedMapping = STARTER_LINE_PIPLUP,
        .expectedSpeciesOwned = TRUE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_NO_RELIC_OTHER_LINE] = {
        .code = COMPOUND_STRING("E1"), .label = COMPOUND_STRING("No Relic, Chimchar not owned"),
        .purpose = COMPOUND_STRING("Checks that the Chimchar line is\nnot owned when Turtwig is the\nselected starter and no Relic is\nin the Bag."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = 0,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = FALSE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_LEGACY_INFERNAPE] = {
        .code = COMPOUND_STRING("F1"), .label = COMPOUND_STRING("Legacy save: Infernape Relic"),
        .purpose = COMPOUND_STRING("Checks that a legacy Hoenn save\nkeeps its legacy starter getters\nand treats only the Infernape\nRelic line as owned."),
        .system = PHASE_G_SYSTEM_LEGACY_HOENN, .starter = 0, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE,
        .expectedOwnedMask = PHASE_G_OWNS_CHIMCHAR,
        .expectedOwnedLine = STARTER_LINE_NONE, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = TRUE, .expectedMarker = FALSE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_LEGACY_TORTERRA] = {
        .code = COMPOUND_STRING("F2"), .label = COMPOUND_STRING("Legacy save: Torterra Relic"),
        .purpose = COMPOUND_STRING("Checks that a legacy Hoenn save\nkeeps its legacy starter getters\nand treats only the Torterra\nRelic line as owned."),
        .system = PHASE_G_SYSTEM_LEGACY_HOENN, .starter = 0, .speciesLine = STARTER_LINE_TURTWIG,
        .item = ITEM_TORTERRA_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_TORTERRA,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG,
        .expectedOwnedLine = STARTER_LINE_NONE, .expectedMapping = STARTER_LINE_TURTWIG,
        .expectedSpeciesOwned = TRUE, .expectedMarker = FALSE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_LEGACY_EMPOLEON] = {
        .code = COMPOUND_STRING("F3"), .label = COMPOUND_STRING("Legacy save: Empoleon Relic"),
        .purpose = COMPOUND_STRING("Checks that a legacy Hoenn save\nkeeps its legacy starter getters\nand treats only the Empoleon\nRelic line as owned."),
        .system = PHASE_G_SYSTEM_LEGACY_HOENN, .starter = 0, .speciesLine = STARTER_LINE_PIPLUP,
        .item = ITEM_EMPOLEON_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_EMPOLEON,
        .expectedOwnedMask = PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_NONE, .expectedMapping = STARTER_LINE_PIPLUP,
        .expectedSpeciesOwned = TRUE, .expectedMarker = FALSE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_UNKNOWN_INFERNAPE] = {
        .code = COMPOUND_STRING("G1"), .label = COMPOUND_STRING("Unknown save: Infernape Relic"),
        .purpose = COMPOUND_STRING("Checks that an unknown save\nreports no starter species and\nstill treats the Infernape Relic\nline as owned."),
        .system = PHASE_G_SYSTEM_UNKNOWN, .starter = 3, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = PHASE_G_RELIC_BAG_INFERNAPE,
        .expectedOwnedMask = PHASE_G_OWNS_CHIMCHAR,
        .expectedOwnedLine = STARTER_LINE_NONE, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = TRUE, .expectedMarker = FALSE, .expectedIsStarterInParty = FALSE,
    },
    [PHASE_G_TEST_HELD_ITEM_ONLY] = {
        .code = COMPOUND_STRING("H1"), .label = COMPOUND_STRING("Held Infernape Relic ignored"),
        .purpose = COMPOUND_STRING("Checks that an Infernape Relic\nheld by a Pokemon, and not in\nthe Bag, does not count as\nrelic ownership."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 0, .speciesLine = STARTER_LINE_CHIMCHAR,
        .item = ITEM_INFERNAPE_RELIC, .bagRelicMask = 0, .special = PHASE_G_SPECIAL_HELD_ITEM,
        .expectedOwnedMask = PHASE_G_OWNS_TURTWIG,
        .expectedOwnedLine = STARTER_LINE_TURTWIG, .expectedMapping = STARTER_LINE_CHIMCHAR,
        .expectedSpeciesOwned = FALSE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
    [PHASE_G_TEST_PC_ITEM_ONLY] = {
        .code = COMPOUND_STRING("H2"), .label = COMPOUND_STRING("PC Torterra Relic ignored"),
        .purpose = COMPOUND_STRING("Checks that a Torterra Relic\nstored in the PC, and not in\nthe Bag, does not count as\nrelic ownership."),
        .system = PHASE_G_SYSTEM_NEW_SINNOH, .starter = 2, .speciesLine = STARTER_LINE_TURTWIG,
        .item = ITEM_TORTERRA_RELIC, .bagRelicMask = 0, .special = PHASE_G_SPECIAL_PC_ITEM,
        .expectedOwnedMask = PHASE_G_OWNS_PIPLUP,
        .expectedOwnedLine = STARTER_LINE_PIPLUP, .expectedMapping = STARTER_LINE_TURTWIG,
        .expectedSpeciesOwned = FALSE, .expectedMarker = TRUE, .expectedIsStarterInParty = TRUE,
    },
};

static const u8 sErrorUnknownTest[] = _("Phase G setup failed:\nunknown test ID.");
static const u8 sErrorInvalidConfig[] = _("Phase G setup failed:\ninvalid test configuration.");
static const u8 sErrorParty[] = _("Phase G setup failed:\nplayer party state did not apply.");
static const u8 sErrorBag[] = _("Phase G setup failed:\nBag relic state did not apply.");
static const u8 sErrorHeldItem[] = _("Phase G setup failed:\nheld item state did not apply.");
static const u8 sErrorPCItem[] = _("Phase G setup failed:\nPC item state did not apply.");
static const u8 sErrorSystem[] = _("Phase G setup failed:\nstarter system did not apply.");

EWRAM_DATA static struct Bag sSavedBag = {0};
EWRAM_DATA static struct Pokemon sSavedParty[PARTY_SIZE] = {0};
EWRAM_DATA static struct ItemSlot sSavedPCItems[PC_ITEMS_COUNT] = {0};
EWRAM_DATA static u8 sSavedPartyCount = 0;

struct PhaseGResult
{
    u8 system;
    bool8 marker;
    u8 selectedLine;
    u8 ownedLine;
    u8 mapping;
    bool8 owns[4];
    bool8 speciesOwned[4];
    bool8 isStarterInParty;
    bool8 testedInBag;
    u8 bagMask;
    enum Item heldItem;
    bool8 pcHasItem;
    enum Species ownedStarterSpecies;
    enum Species baseStarterSpecies;
    enum Species legacyStarterSpecies;
    bool8 legacyIspRelic;
};

static void SetPhaseGError(const u8 *message)
{
    StringCopy(gStringVar1, message);
}

static const u8 *GetSystemName(u8 system)
{
    switch (system)
    {
    case STARTER_SYSTEM_NEW_SINNOH:
        return COMPOUND_STRING("New Sinnoh");
    case STARTER_SYSTEM_LEGACY_HOENN:
        return COMPOUND_STRING("Legacy Hoenn");
    case STARTER_SYSTEM_UNKNOWN:
    default:
        return COMPOUND_STRING("Unknown");
    }
}

static const u8 *GetSpeciesNameOrNone(enum Species species)
{
    if (species == SPECIES_NONE)
        return COMPOUND_STRING("None");
    return GetSpeciesName(species);
}

static const u8 *GetLineName(u8 line)
{
    switch (line)
    {
    case STARTER_LINE_TURTWIG:
        return COMPOUND_STRING("Turtwig");
    case STARTER_LINE_CHIMCHAR:
        return COMPOUND_STRING("Chimchar");
    case STARTER_LINE_PIPLUP:
        return COMPOUND_STRING("Piplup");
    case STARTER_LINE_NONE:
    default:
        return COMPOUND_STRING("None");
    }
}

static const u8 *GetSetupStarterName(const struct PhaseGTestConfig *config)
{
    if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN)
        return COMPOUND_STRING("Not used (legacy)");
    if (config->system == PHASE_G_SYSTEM_UNKNOWN)
        return COMPOUND_STRING("Unknown");
    return GetLineName(StarterOwnership_GetLineForStarter(config->starter));
}

static bool32 IsRelicItem(enum Item item)
{
    return item == ITEM_INFERNAPE_RELIC
        || item == ITEM_TORTERRA_RELIC
        || item == ITEM_EMPOLEON_RELIC;
}

static bool32 IsConfiguredRelicInBag(const struct PhaseGTestConfig *config)
{
    if (config->item == ITEM_INFERNAPE_RELIC)
        return (config->bagRelicMask & PHASE_G_RELIC_BAG_INFERNAPE) != 0;
    if (config->item == ITEM_TORTERRA_RELIC)
        return (config->bagRelicMask & PHASE_G_RELIC_BAG_TORTERRA) != 0;
    if (config->item == ITEM_EMPOLEON_RELIC)
        return (config->bagRelicMask & PHASE_G_RELIC_BAG_EMPOLEON) != 0;
    return FALSE;
}

static u8 *AppendYesNo(u8 *end, bool32 value)
{
    return StringCopy(end, value ? COMPOUND_STRING("YES") : COMPOUND_STRING("NO"));
}

static void BackupState(void)
{
    memcpy(&sSavedBag, &gSaveBlock1Ptr->bag, sizeof(sSavedBag));
    memcpy(sSavedParty, gParties[B_TRAINER_PLAYER], sizeof(sSavedParty));
    memcpy(sSavedPCItems, gSaveBlock1Ptr->pcItems, sizeof(sSavedPCItems));
    sSavedPartyCount = gPartiesCount[B_TRAINER_PLAYER];
}

static void RestoreState(void)
{
    memcpy(&gSaveBlock1Ptr->bag, &sSavedBag, sizeof(sSavedBag));
    memcpy(gParties[B_TRAINER_PLAYER], sSavedParty, sizeof(sSavedParty));
    memcpy(gSaveBlock1Ptr->pcItems, sSavedPCItems, sizeof(sSavedPCItems));
    gPartiesCount[B_TRAINER_PLAYER] = sSavedPartyCount;
}

static bool32 SetSinglePartySpecies(enum Species species)
{
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], species, PHASE_G_PARTY_LEVEL, 0, OTID_STRUCT_PLAYER_ID);
    CalculateMonStats(&gParties[B_TRAINER_PLAYER][0]);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    return CalculatePlayerPartyCount() == 1;
}

static bool32 ConfigureParty(const struct PhaseGTestConfig *config)
{
    u32 i;
    enum StarterLine line;

    ZeroPlayerPartyMons();

    if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN)
    {
        for (i = 0; i < ARRAY_COUNT(sLegacyPartySpecies); i++)
        {
            CreateMon(&gParties[B_TRAINER_PLAYER][i], sLegacyPartySpecies[i], PHASE_G_PARTY_LEVEL, 0, OTID_STRUCT_PLAYER_ID);
            CalculateMonStats(&gParties[B_TRAINER_PLAYER][i]);
        }
        gPartiesCount[B_TRAINER_PLAYER] = ARRAY_COUNT(sLegacyPartySpecies);
    }
    else
    {
        if (config->system == PHASE_G_SYSTEM_NEW_SINNOH)
            line = StarterOwnership_GetLineForStarter(config->starter);
        else
            line = STARTER_LINE_TURTWIG;

        if (line < STARTER_LINE_TURTWIG || line > STARTER_LINE_PIPLUP)
            return FALSE;

        for (i = 0; i < 3; i++)
        {
            CreateMon(&gParties[B_TRAINER_PLAYER][i], sStarterLineSpecies[line][i], PHASE_G_PARTY_LEVEL, 0, OTID_STRUCT_PLAYER_ID);
            CalculateMonStats(&gParties[B_TRAINER_PLAYER][i]);
        }
        gPartiesCount[B_TRAINER_PLAYER] = 3;
    }

    return CalculatePlayerPartyCount() == 3;
}

static bool32 ConfigureSystem(const struct PhaseGTestConfig *config)
{
    VarSet(VAR_STARTER_MON, config->starter);

    if (config->system == PHASE_G_SYSTEM_NEW_SINNOH)
    {
        FlagSet(FLAG_SYSTEM_NEW_SINNOH);
        FlagSet(FLAG_SYS_POKEMON_GET);
    }
    else if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN)
    {
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
        FlagSet(FLAG_SYS_POKEMON_GET);
    }
    else
    {
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
        FlagClear(FLAG_SYS_POKEMON_GET);
    }

    return StarterOwnership_GetSystem() == config->system;
}

static bool32 ConfigureBag(const struct PhaseGTestConfig *config)
{
    u32 i;
    u16 count;
    bool32 present;

    for (i = 0; i < ARRAY_COUNT(sRelicItems); i++)
    {
        count = CountTotalItemQuantityInBag(sRelicItems[i]);
        if (count != 0 && !RemoveBagItem(sRelicItems[i], count))
            return FALSE;
    }

    for (i = 0; i < ARRAY_COUNT(sRelicItems); i++)
    {
        if (!(config->bagRelicMask & (1 << i)))
            continue;
        if (!CheckBagHasItem(sRelicItems[i], 1) && !AddBagItem(sRelicItems[i], 1))
            return FALSE;
    }

    for (i = 0; i < ARRAY_COUNT(sRelicItems); i++)
    {
        present = (config->bagRelicMask & (1 << i)) != 0;
        if (CheckBagHasItem(sRelicItems[i], 1) != present)
            return FALSE;
    }

    return TRUE;
}

static bool32 ConfigureSpecialItem(const struct PhaseGTestConfig *config)
{
    u16 item;

    if (config->special == PHASE_G_SPECIAL_HELD_ITEM)
    {
        item = config->item;
        if (CalculatePlayerPartyCount() == 0)
            return FALSE;
        SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM, &item);
        return GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM) == config->item;
    }

    if (config->special == PHASE_G_SPECIAL_PC_ITEM)
    {
        if (!CheckPCHasItem(config->item, 1) && !AddPCItem(config->item, 1))
            return FALSE;
        return CheckPCHasItem(config->item, 1);
    }

    return TRUE;
}

static bool32 ValidateState(const struct PhaseGTestConfig *config)
{
    if (StarterOwnership_GetSystem() != config->system
     || FlagGet(FLAG_SYSTEM_NEW_SINNOH) != (config->system == PHASE_G_SYSTEM_NEW_SINNOH))
    {
        SetPhaseGError(sErrorSystem);
        return FALSE;
    }

    if (CalculatePlayerPartyCount() == 0)
    {
        SetPhaseGError(sErrorParty);
        return FALSE;
    }

    if (CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1) != ((config->bagRelicMask & PHASE_G_RELIC_BAG_INFERNAPE) != 0)
     || CheckBagHasItem(ITEM_TORTERRA_RELIC, 1) != ((config->bagRelicMask & PHASE_G_RELIC_BAG_TORTERRA) != 0)
     || CheckBagHasItem(ITEM_EMPOLEON_RELIC, 1) != ((config->bagRelicMask & PHASE_G_RELIC_BAG_EMPOLEON) != 0))
    {
        SetPhaseGError(sErrorBag);
        return FALSE;
    }

    if (config->special == PHASE_G_SPECIAL_HELD_ITEM
     && GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM) != config->item)
    {
        SetPhaseGError(sErrorHeldItem);
        return FALSE;
    }

    if (config->special == PHASE_G_SPECIAL_PC_ITEM && !CheckPCHasItem(config->item, 1))
    {
        SetPhaseGError(sErrorPCItem);
        return FALSE;
    }

    return TRUE;
}

static u8 BuildOwnedMask(const struct PhaseGResult *result)
{
    u8 mask = 0;

    if (result->owns[STARTER_LINE_TURTWIG])
        mask |= PHASE_G_OWNS_TURTWIG;
    if (result->owns[STARTER_LINE_CHIMCHAR])
        mask |= PHASE_G_OWNS_CHIMCHAR;
    if (result->owns[STARTER_LINE_PIPLUP])
        mask |= PHASE_G_OWNS_PIPLUP;
    return mask;
}

static void CollectResults(const struct PhaseGTestConfig *config, struct PhaseGResult *result)
{
    u32 i;
    u16 held;

    result->system = StarterOwnership_GetSystem();
    result->marker = FlagGet(FLAG_SYSTEM_NEW_SINNOH);
    result->selectedLine = StarterOwnership_GetLineForStarter(VarGet(VAR_STARTER_MON));
    result->ownedLine = StarterOwnership_GetOwnedLine();
    result->mapping = StarterOwnership_GetLineForRelic(config->item);

    for (i = STARTER_LINE_TURTWIG; i <= STARTER_LINE_PIPLUP; i++)
        result->owns[i] = StarterOwnership_OwnsLine(i);

    for (i = 0; i < 4; i++)
        result->speciesOwned[i] = StarterOwnership_IsOwnedSpecies(sStarterLineSpecies[config->speciesLine][i]);

    result->isStarterInParty = IsStarterInParty();
    result->testedInBag = CheckBagHasItem(config->item, 1);
    result->bagMask = 0;
    if (CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1))
        result->bagMask |= PHASE_G_RELIC_BAG_INFERNAPE;
    if (CheckBagHasItem(ITEM_TORTERRA_RELIC, 1))
        result->bagMask |= PHASE_G_RELIC_BAG_TORTERRA;
    if (CheckBagHasItem(ITEM_EMPOLEON_RELIC, 1))
        result->bagMask |= PHASE_G_RELIC_BAG_EMPOLEON;

    held = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM);
    result->heldItem = held;
    result->pcHasItem = CheckPCHasItem(config->item, 1);
    result->ownedStarterSpecies = StarterOwnership_GetOwnedStarterSpecies();
    result->baseStarterSpecies = StarterOwnership_GetBaseStarterSpecies();
    result->legacyStarterSpecies = StarterOwnership_GetLegacyStarterSpecies();
    result->legacyIspRelic = FALSE;
}

static bool32 EvaluateChecks(const struct PhaseGTestConfig *config, const struct PhaseGResult *result)
{
    u32 i;

    if (result->system != config->system
     || result->marker != config->expectedMarker
     || result->ownedLine != config->expectedOwnedLine
     || result->mapping != config->expectedMapping
     || BuildOwnedMask(result) != config->expectedOwnedMask
     || result->bagMask != config->bagRelicMask
     || result->isStarterInParty != config->expectedIsStarterInParty)
        return FALSE;

    for (i = 0; i < 4; i++)
    {
        if (result->speciesOwned[i] != config->expectedSpeciesOwned)
            return FALSE;
    }

    if (config->special == PHASE_G_SPECIAL_HELD_ITEM
     && (result->heldItem != config->item || result->testedInBag))
        return FALSE;

    if (config->special == PHASE_G_SPECIAL_PC_ITEM
     && (!result->pcHasItem || result->testedInBag))
        return FALSE;

    if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN
     && (result->baseStarterSpecies != SPECIES_TREECKO
      || result->legacyStarterSpecies != SPECIES_TREECKO
      || result->ownedStarterSpecies != SPECIES_NONE
      || result->legacyIspRelic))
        return FALSE;

    if (config->system == PHASE_G_SYSTEM_UNKNOWN
     && (result->ownedStarterSpecies != SPECIES_NONE
      || result->baseStarterSpecies != SPECIES_NONE
      || result->legacyStarterSpecies != SPECIES_NONE))
        return FALSE;

    return TRUE;
}

static u8 *AppendExpectedActualText(u8 *end, const u8 *label, const u8 *expected, const u8 *actual)
{
    end = StringCopy(end, label);
    end = StringCopy(end, COMPOUND_STRING(": expected "));
    end = StringCopy(end, expected);
    end = StringCopy(end, COMPOUND_STRING(", got "));
    end = StringCopy(end, actual);
    return StringCopy(end, COMPOUND_STRING("\n"));
}

static u8 *AppendExpectedActualYesNo(u8 *end, const u8 *label, bool32 expected, bool32 actual)
{
    return AppendExpectedActualText(end, label,
        expected ? COMPOUND_STRING("YES") : COMPOUND_STRING("NO"),
        actual ? COMPOUND_STRING("YES") : COMPOUND_STRING("NO"));
}

static u8 *AppendExpectedActualSpecies(u8 *end, enum Species species, bool32 expected, bool32 actual)
{
    end = StringCopy(end, COMPOUND_STRING("Owns "));
    end = StringCopy(end, GetSpeciesName(species));
    end = StringCopy(end, COMPOUND_STRING(": expected "));
    end = StringCopy(end, expected ? COMPOUND_STRING("YES") : COMPOUND_STRING("NO"));
    end = StringCopy(end, COMPOUND_STRING(", got "));
    end = StringCopy(end, actual ? COMPOUND_STRING("YES") : COMPOUND_STRING("NO"));
    return StringCopy(end, COMPOUND_STRING("\n"));
}

static u8 *BuildMismatchReport(const struct PhaseGTestConfig *config, const struct PhaseGResult *result, u8 *end)
{
    u32 i;
    bool32 expected;

    if (result->system != config->system)
        end = AppendExpectedActualText(end, COMPOUND_STRING("Save type"), GetSystemName(config->system), GetSystemName(result->system));
    if (result->marker != config->expectedMarker)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("New-system marker"), config->expectedMarker, result->marker);
    if (result->ownedLine != config->expectedOwnedLine)
        end = AppendExpectedActualText(end, COMPOUND_STRING("Owned starter line"), GetLineName(config->expectedOwnedLine), GetLineName(result->ownedLine));
    if (result->mapping != config->expectedMapping)
        end = AppendExpectedActualText(end, COMPOUND_STRING("Relic line"), GetLineName(config->expectedMapping), GetLineName(result->mapping));

    expected = (config->expectedOwnedMask & PHASE_G_OWNS_TURTWIG) != 0;
    if (result->owns[STARTER_LINE_TURTWIG] != expected)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Owns Turtwig line"), expected, result->owns[STARTER_LINE_TURTWIG]);
    expected = (config->expectedOwnedMask & PHASE_G_OWNS_CHIMCHAR) != 0;
    if (result->owns[STARTER_LINE_CHIMCHAR] != expected)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Owns Chimchar line"), expected, result->owns[STARTER_LINE_CHIMCHAR]);
    expected = (config->expectedOwnedMask & PHASE_G_OWNS_PIPLUP) != 0;
    if (result->owns[STARTER_LINE_PIPLUP] != expected)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Owns Piplup line"), expected, result->owns[STARTER_LINE_PIPLUP]);

    if (result->isStarterInParty != config->expectedIsStarterInParty)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Starter in party"), config->expectedIsStarterInParty, result->isStarterInParty);

    for (i = 0; i < 4; i++)
    {
        if (result->speciesOwned[i] != config->expectedSpeciesOwned)
            end = AppendExpectedActualSpecies(end, sStarterLineSpecies[config->speciesLine][i], config->expectedSpeciesOwned, result->speciesOwned[i]);
    }

    expected = (config->bagRelicMask & PHASE_G_RELIC_BAG_INFERNAPE) != 0;
    if (((result->bagMask & PHASE_G_RELIC_BAG_INFERNAPE) != 0) != expected)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Infernape Relic in Bag"), expected, (result->bagMask & PHASE_G_RELIC_BAG_INFERNAPE) != 0);
    expected = (config->bagRelicMask & PHASE_G_RELIC_BAG_TORTERRA) != 0;
    if (((result->bagMask & PHASE_G_RELIC_BAG_TORTERRA) != 0) != expected)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Torterra Relic in Bag"), expected, (result->bagMask & PHASE_G_RELIC_BAG_TORTERRA) != 0);
    expected = (config->bagRelicMask & PHASE_G_RELIC_BAG_EMPOLEON) != 0;
    if (((result->bagMask & PHASE_G_RELIC_BAG_EMPOLEON) != 0) != expected)
        end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Empoleon Relic in Bag"), expected, (result->bagMask & PHASE_G_RELIC_BAG_EMPOLEON) != 0);

    if (config->special == PHASE_G_SPECIAL_HELD_ITEM)
    {
        if (result->heldItem != config->item)
        {
            end = StringCopy(end, COMPOUND_STRING("Held item: expected "));
            end = CopyItemName(config->item, end);
            end = StringCopy(end, COMPOUND_STRING(", got "));
            end = CopyItemName(result->heldItem, end);
            end = StringCopy(end, COMPOUND_STRING("\n"));
        }
        if (result->testedInBag)
            end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Tested item in Bag"), FALSE, result->testedInBag);
    }
    if (config->special == PHASE_G_SPECIAL_PC_ITEM)
    {
        if (!result->pcHasItem)
            end = AppendExpectedActualYesNo(end, COMPOUND_STRING("PC has item"), TRUE, result->pcHasItem);
        if (result->testedInBag)
            end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Tested item in Bag"), FALSE, result->testedInBag);
    }

    if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN)
    {
        if (result->baseStarterSpecies != SPECIES_TREECKO)
            end = AppendExpectedActualText(end, COMPOUND_STRING("Legacy base starter"), GetSpeciesName(SPECIES_TREECKO), GetSpeciesName(result->baseStarterSpecies));
        if (result->legacyStarterSpecies != SPECIES_TREECKO)
            end = AppendExpectedActualText(end, COMPOUND_STRING("Legacy starter species"), GetSpeciesName(SPECIES_TREECKO), GetSpeciesName(result->legacyStarterSpecies));
        if (result->ownedStarterSpecies != SPECIES_NONE)
            end = AppendExpectedActualText(end, COMPOUND_STRING("Legacy owned starter"), COMPOUND_STRING("None"), GetSpeciesName(result->ownedStarterSpecies));
        if (result->legacyIspRelic)
            end = AppendExpectedActualYesNo(end, COMPOUND_STRING("Legacy starter in party"), FALSE, result->legacyIspRelic);
    }
    if (config->system == PHASE_G_SYSTEM_UNKNOWN)
    {
        if (result->ownedStarterSpecies != SPECIES_NONE)
            end = AppendExpectedActualText(end, COMPOUND_STRING("Owned starter species"), COMPOUND_STRING("None"), GetSpeciesName(result->ownedStarterSpecies));
        if (result->baseStarterSpecies != SPECIES_NONE)
            end = AppendExpectedActualText(end, COMPOUND_STRING("Base starter species"), COMPOUND_STRING("None"), GetSpeciesName(result->baseStarterSpecies));
        if (result->legacyStarterSpecies != SPECIES_NONE)
            end = AppendExpectedActualText(end, COMPOUND_STRING("Legacy starter species"), COMPOUND_STRING("None"), GetSpeciesName(result->legacyStarterSpecies));
    }

    if (end == gStringVar4)
        end = StringCopy(end, COMPOUND_STRING("No mismatches recorded."));
    return end;
}

static void BuildReport(const struct PhaseGTestConfig *config, const struct PhaseGResult *result, bool32 checkOk)
{
    u8 *end;
    bool32 held = config->special == PHASE_G_SPECIAL_HELD_ITEM;
    bool32 pc = config->special == PHASE_G_SPECIAL_PC_ITEM;

    end = gStringVar1;
    end = StringCopy(end, COMPOUND_STRING("PHASE G TEST "));
    end = StringCopy(end, config->code);
    end = StringCopy(end, checkOk ? COMPOUND_STRING(": PASS\n") : COMPOUND_STRING(": FAIL\n"));
    end = StringCopy(end, config->label);
    end = StringCopy(end, COMPOUND_STRING("\n\nPurpose:\n"));
    StringCopy(end, config->purpose);

    end = gStringVar2;
    end = StringCopy(end, COMPOUND_STRING("Setup:\nSave: "));
    end = StringCopy(end, GetSystemName(config->system));
    end = StringCopy(end, COMPOUND_STRING("\nMarker: "));
    end = StringCopy(end, config->system == PHASE_G_SYSTEM_NEW_SINNOH ? COMPOUND_STRING("set") : COMPOUND_STRING("not set"));
    end = StringCopy(end, COMPOUND_STRING("\nSelected starter: "));
    end = StringCopy(end, GetSetupStarterName(config));
    end = StringCopy(end, COMPOUND_STRING("\nItem: "));
    end = CopyItemName(config->item, end);
    end = StringCopy(end, COMPOUND_STRING("\nLocation: "));
    if (!IsRelicItem(config->item))
        end = StringCopy(end, COMPOUND_STRING("Not a Relic item"));
    else if (held)
        end = StringCopy(end, COMPOUND_STRING("Held by a Pokemon"));
    else if (pc)
        end = StringCopy(end, COMPOUND_STRING("Stored in the PC"));
    else if (IsConfiguredRelicInBag(config))
        end = StringCopy(end, COMPOUND_STRING("In the Bag"));
    else
        end = StringCopy(end, COMPOUND_STRING("Not in the Bag"));
    end = StringCopy(end, COMPOUND_STRING("\n\nExpected:\nStarter line owned: "));
    end = StringCopy(end, GetLineName(config->expectedOwnedLine));
    end = StringCopy(end, COMPOUND_STRING("\nRelic line: "));
    end = StringCopy(end, GetLineName(config->expectedMapping));
    end = StringCopy(end, COMPOUND_STRING("\nOwned: Turtwig "));
    end = AppendYesNo(end, (config->expectedOwnedMask & PHASE_G_OWNS_TURTWIG) != 0);
    end = StringCopy(end, COMPOUND_STRING(", Chimchar "));
    end = AppendYesNo(end, (config->expectedOwnedMask & PHASE_G_OWNS_CHIMCHAR) != 0);
    end = StringCopy(end, COMPOUND_STRING(", Piplup "));
    end = AppendYesNo(end, (config->expectedOwnedMask & PHASE_G_OWNS_PIPLUP) != 0);
    end = StringCopy(end, COMPOUND_STRING("\nIn party: "));
    AppendYesNo(end, config->expectedIsStarterInParty);

    end = gStringVar3;
    end = StringCopy(end, COMPOUND_STRING("Actual:\nSave: "));
    end = StringCopy(end, GetSystemName(result->system));
    end = StringCopy(end, COMPOUND_STRING(" (marker "));
    end = StringCopy(end, result->marker ? COMPOUND_STRING("set") : COMPOUND_STRING("not set"));
    end = StringCopy(end, COMPOUND_STRING(")\nOwned starter line: "));
    end = StringCopy(end, GetLineName(result->ownedLine));
    end = StringCopy(end, COMPOUND_STRING("\nRelic line: "));
    end = StringCopy(end, GetLineName(result->mapping));
    end = StringCopy(end, COMPOUND_STRING("\nOwned: Turtwig "));
    end = AppendYesNo(end, result->owns[STARTER_LINE_TURTWIG]);
    end = StringCopy(end, COMPOUND_STRING(", Chimchar "));
    end = AppendYesNo(end, result->owns[STARTER_LINE_CHIMCHAR]);
    end = StringCopy(end, COMPOUND_STRING(", Piplup "));
    end = AppendYesNo(end, result->owns[STARTER_LINE_PIPLUP]);
    end = StringCopy(end, COMPOUND_STRING("\nIn party: "));
    end = AppendYesNo(end, result->isStarterInParty);
    StringCopy(end, checkOk ? COMPOUND_STRING("\n\nResult: PASS") : COMPOUND_STRING("\n\nResult: FAIL"));

    end = gStringVar4;
    if (!checkOk)
    {
        end = StringCopy(end, COMPOUND_STRING("Result: FAIL\nExpected vs actual:\n"));
        BuildMismatchReport(config, result, end);
        return;
    }

    end = StringCopy(end, COMPOUND_STRING("Detailed results:\nSave type: "));
    end = StringCopy(end, GetSystemName(result->system));
    end = StringCopy(end, COMPOUND_STRING("\nNew-system marker: "));
    end = StringCopy(end, result->marker ? COMPOUND_STRING("set") : COMPOUND_STRING("not set"));
    end = StringCopy(end, COMPOUND_STRING("\nSelected starter line: "));
    end = StringCopy(end, GetLineName(result->selectedLine));
    end = StringCopy(end, COMPOUND_STRING("\nOwned starter line: "));
    end = StringCopy(end, GetLineName(result->ownedLine));
    end = StringCopy(end, COMPOUND_STRING("\nRelic line: "));
    end = StringCopy(end, GetLineName(result->mapping));
    end = StringCopy(end, COMPOUND_STRING("\nOwns Turtwig line: "));
    end = AppendYesNo(end, result->owns[STARTER_LINE_TURTWIG]);
    end = StringCopy(end, COMPOUND_STRING("\nOwns Chimchar line: "));
    end = AppendYesNo(end, result->owns[STARTER_LINE_CHIMCHAR]);
    end = StringCopy(end, COMPOUND_STRING("\nOwns Piplup line: "));
    end = AppendYesNo(end, result->owns[STARTER_LINE_PIPLUP]);
    end = StringCopy(end, COMPOUND_STRING("\nStarter in party check: "));
    end = AppendYesNo(end, result->isStarterInParty);
    end = StringCopy(end, COMPOUND_STRING("\nSpecies checks for "));
    end = StringCopy(end, GetLineName(config->speciesLine));
    end = StringCopy(end, COMPOUND_STRING(" line:\nBase "));
    end = StringCopy(end, GetSpeciesName(sStarterLineSpecies[config->speciesLine][0]));
    end = StringCopy(end, COMPOUND_STRING(": "));
    end = AppendYesNo(end, result->speciesOwned[0]);
    end = StringCopy(end, COMPOUND_STRING("\nMid "));
    end = StringCopy(end, GetSpeciesName(sStarterLineSpecies[config->speciesLine][1]));
    end = StringCopy(end, COMPOUND_STRING(": "));
    end = AppendYesNo(end, result->speciesOwned[1]);
    end = StringCopy(end, COMPOUND_STRING("\nFinal "));
    end = StringCopy(end, GetSpeciesName(sStarterLineSpecies[config->speciesLine][2]));
    end = StringCopy(end, COMPOUND_STRING(": "));
    end = AppendYesNo(end, result->speciesOwned[2]);
    end = StringCopy(end, COMPOUND_STRING("\nAncestral form: "));
    end = AppendYesNo(end, result->speciesOwned[3]);
    end = StringCopy(end, COMPOUND_STRING("\n\nRelics in Bag:\nInfernape Relic: "));
    end = AppendYesNo(end, (result->bagMask & PHASE_G_RELIC_BAG_INFERNAPE) != 0);
    end = StringCopy(end, COMPOUND_STRING("\nTorterra Relic: "));
    end = AppendYesNo(end, (result->bagMask & PHASE_G_RELIC_BAG_TORTERRA) != 0);
    end = StringCopy(end, COMPOUND_STRING("\nEmpoleon Relic: "));
    end = AppendYesNo(end, (result->bagMask & PHASE_G_RELIC_BAG_EMPOLEON) != 0);
    end = StringCopy(end, COMPOUND_STRING("\nTested item in Bag: "));
    end = AppendYesNo(end, result->testedInBag);

    if (held)
    {
        end = StringCopy(end, COMPOUND_STRING("\nHeld item: "));
        end = CopyItemName(result->heldItem, end);
    }
    else if (pc)
    {
        end = StringCopy(end, COMPOUND_STRING("\nPC item: "));
        end = CopyItemName(config->item, end);
        end = StringCopy(end, COMPOUND_STRING("\nPC has item: "));
        end = AppendYesNo(end, result->pcHasItem);
        end = StringCopy(end, COMPOUND_STRING("\nBag has item: "));
        end = AppendYesNo(end, result->testedInBag);
    }
    else if (!IsRelicItem(config->item))
    {
        end = StringCopy(end, COMPOUND_STRING("\nOrdinary item checked: "));
        end = CopyItemName(config->item, end);
    }

    if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN)
    {
        end = StringCopy(end, COMPOUND_STRING("\n\nLegacy Hoenn checks:\nLegacy base starter: "));
        end = StringCopy(end, GetSpeciesName(result->baseStarterSpecies));
        end = StringCopy(end, COMPOUND_STRING("\nLegacy starter species: "));
        end = StringCopy(end, GetSpeciesName(result->legacyStarterSpecies));
        end = StringCopy(end, COMPOUND_STRING("\nLegacy owned starter: "));
        end = StringCopy(end, GetSpeciesNameOrNone(result->ownedStarterSpecies));
        end = StringCopy(end, COMPOUND_STRING("\nLegacy starter in party: "));
        end = AppendYesNo(end, result->legacyIspRelic);
    }
    else if (config->system == PHASE_G_SYSTEM_UNKNOWN)
    {
        end = StringCopy(end, COMPOUND_STRING("\n\nUnknown save checks:\nOwned starter species: "));
        end = StringCopy(end, GetSpeciesNameOrNone(result->ownedStarterSpecies));
        end = StringCopy(end, COMPOUND_STRING("\nBase starter species: "));
        end = StringCopy(end, GetSpeciesName(result->baseStarterSpecies));
        end = StringCopy(end, COMPOUND_STRING("\nLegacy starter species: "));
        end = StringCopy(end, GetSpeciesName(result->legacyStarterSpecies));
    }

    StringCopy(end, COMPOUND_STRING("\n\nOwnership rules:\n- Selected starter line is\nalways owned.\n- A Relic adds its line only\nwhile it is in the Bag.\n- A Relic held by a Pokemon or\nstored in the PC does not count.\n"));
}

static bool32 ValidateConfig(const struct PhaseGTestConfig *config)
{
    if (config->system > PHASE_G_SYSTEM_LEGACY_HOENN)
        return FALSE;
    if (config->system == PHASE_G_SYSTEM_UNKNOWN)
    {
        if (config->starter < 3)
            return FALSE;
    }
    else if (config->starter >= 3)
    {
        return FALSE;
    }
    if (config->speciesLine < STARTER_LINE_TURTWIG || config->speciesLine > STARTER_LINE_PIPLUP)
        return FALSE;
    if (config->item == ITEM_NONE)
        return FALSE;
    if (config->bagRelicMask & ~(PHASE_G_RELIC_BAG_INFERNAPE | PHASE_G_RELIC_BAG_TORTERRA | PHASE_G_RELIC_BAG_EMPOLEON))
        return FALSE;
    if (config->special > PHASE_G_SPECIAL_PC_ITEM)
        return FALSE;
    return TRUE;
}

u32 PhaseGTestSuite_GetCount(void)
{
    return PHASE_G_TEST_COUNT;
}

const struct PhaseGTestConfig *PhaseGTestSuite_GetConfig(u32 testId)
{
    if (testId >= PHASE_G_TEST_COUNT)
        return NULL;
    return &sPhaseGTests[testId];
}

const u8 *PhaseGTestSuite_GetLastError(void)
{
    return gStringVar1;
}

bool32 PhaseGTestSuite_Apply(u32 testId)
{
    const struct PhaseGTestConfig *config;
    struct PhaseGResult result = {0};
    bool32 checkOk;
    enum Species relicBaseSpecies;

    gStringVar1[0] = EOS;

    if (testId >= PHASE_G_TEST_COUNT)
    {
        SetPhaseGError(sErrorUnknownTest);
        return FALSE;
    }

    config = &sPhaseGTests[testId];
    if (!ValidateConfig(config))
    {
        SetPhaseGError(sErrorInvalidConfig);
        return FALSE;
    }

    BackupState();

    if (!ConfigureSystem(config))
    {
        SetPhaseGError(sErrorSystem);
        goto Failed;
    }

    if (!ConfigureParty(config))
    {
        SetPhaseGError(sErrorParty);
        goto Failed;
    }

    if (!ConfigureBag(config))
    {
        SetPhaseGError(sErrorBag);
        goto Failed;
    }

    if (!ConfigureSpecialItem(config))
    {
        SetPhaseGError(config->special == PHASE_G_SPECIAL_PC_ITEM ? sErrorPCItem : sErrorHeldItem);
        goto Failed;
    }

    if (!ValidateState(config))
        goto Failed;

    CollectResults(config, &result);

    if (config->system == PHASE_G_SYSTEM_LEGACY_HOENN)
    {
        relicBaseSpecies = sStarterLineSpecies[config->speciesLine][0];
        if (SetSinglePartySpecies(relicBaseSpecies))
            result.legacyIspRelic = IsStarterInParty();
    }

    checkOk = EvaluateChecks(config, &result);
    BuildReport(config, &result, checkOk);
    RestoreState();
    return TRUE;

Failed:
    RestoreState();
    return FALSE;
}

void PhaseGTestSuite_ApplyFromScript(struct ScriptContext *ctx)
{
    u32 testId = VarGet(VAR_0x8004);
    bool32 ok = PhaseGTestSuite_Apply(testId);

    (void)ctx;
    VarSet(VAR_RESULT, ok ? TRUE : FALSE);
}

#else

typedef int PhaseGTestSuiteFrlgPlaceholder;

#endif // !IS_FRLG
