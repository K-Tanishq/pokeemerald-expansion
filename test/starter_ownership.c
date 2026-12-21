#include <string.h>

#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "event_data.h"
#include "field_specials.h"
#include "item.h"
#include "load_save.h"
#include "main.h"
#include "malloc.h"
#include "new_game.h"
#include "overworld.h"
#include "palette.h"
#include "pokemon.h"
#include "quickstart.h"
#include "starter_choose.h"
#include "starter_ownership.h"
#include "test/test.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/vars.h"

static const enum Item sRelicItems[] = {
    ITEM_INFERNAPE_RELIC,
    ITEM_TORTERRA_RELIC,
    ITEM_EMPOLEON_RELIC,
};

static const enum StarterLine sRelicLines[] = {
    STARTER_LINE_CHIMCHAR,
    STARTER_LINE_TURTWIG,
    STARTER_LINE_PIPLUP,
};

static const enum Species sRelicLineSpecies[][4] = {
    { SPECIES_CHIMCHAR, SPECIES_MONFERNO, SPECIES_INFERNAPE, SPECIES_INFERNAPE_ANCESTRAL },
    { SPECIES_TURTWIG, SPECIES_GROTLE, SPECIES_TORTERRA, SPECIES_TORTERRA_ANCESTRAL },
    { SPECIES_PIPLUP, SPECIES_PRINPLUP, SPECIES_EMPOLEON, SPECIES_EMPOLEON_ANCESTRAL },
};

static void ResetStarterTestState(void)
{
    InitEventData();
    ClearBag();
    ZeroPlayerPartyMons();
    gSaveBlock1Ptr->playerPartyCount = 0;
}

static void CreatePartySpecies(enum Species species)
{
    ZeroPlayerPartyMons();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], species, 5, 0, OTID_STRUCT_PLAYER_ID);
    CalculateMonStats(&gParties[B_TRAINER_PLAYER][0]);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
}

static void SetNewSystemSave(u16 selection)
{
    ResetStarterTestState();
    VarSet(VAR_STARTER_MON, selection);
    StarterOwnership_SetNewSystemMarker();
}

TEST("Starter ownership: Turtwig selection produces VAR_STARTER_MON 0 and level-5 Turtwig")
{
    ResetStarterTestState();
    EXPECT_EQ(GetStarterPokemon(0), SPECIES_TURTWIG);
    EXPECT_EQ(StarterOwnership_GetStarterSpecies(0), SPECIES_TURTWIG);
    EXPECT_EQ(StarterOwnership_GetLineForStarter(0), STARTER_LINE_TURTWIG);

    BattleSetup_GiveStarter(0);

    EXPECT_EQ(VarGet(VAR_STARTER_MON), 0);
    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_TURTWIG);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_TURTWIG);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 5);
}

TEST("Starter ownership: Chimchar selection produces VAR_STARTER_MON 1 and level-5 Chimchar")
{
    ResetStarterTestState();
    EXPECT_EQ(GetStarterPokemon(1), SPECIES_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetStarterSpecies(1), SPECIES_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetLineForStarter(1), STARTER_LINE_CHIMCHAR);

    BattleSetup_GiveStarter(1);

    EXPECT_EQ(VarGet(VAR_STARTER_MON), 1);
    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_CHIMCHAR);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CHIMCHAR);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 5);
}

TEST("Starter ownership: Piplup selection produces VAR_STARTER_MON 2 and level-5 Piplup")
{
    ResetStarterTestState();
    EXPECT_EQ(GetStarterPokemon(2), SPECIES_PIPLUP);
    EXPECT_EQ(StarterOwnership_GetStarterSpecies(2), SPECIES_PIPLUP);
    EXPECT_EQ(StarterOwnership_GetLineForStarter(2), STARTER_LINE_PIPLUP);

    BattleSetup_GiveStarter(2);

    EXPECT_EQ(VarGet(VAR_STARTER_MON), 2);
    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_PIPLUP);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_PIPLUP);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 5);
}

TEST("Starter ownership: Turtwig line recognizes both evolutions and Ancestral Torterra")
{
    static const enum Species line[] = {
        SPECIES_TURTWIG,
        SPECIES_GROTLE,
        SPECIES_TORTERRA,
        SPECIES_TORTERRA_ANCESTRAL,
    };
    SetNewSystemSave(0);

    EXPECT_EQ(GetBaseSpecies(SPECIES_TORTERRA_ANCESTRAL), SPECIES_TORTERRA);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_TURTWIG);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_TURTWIG);
    for (u32 i = 0; i < ARRAY_COUNT(line); i++)
    {
        EXPECT_EQ(StarterOwnership_GetLineForSpecies(line[i]), STARTER_LINE_TURTWIG);
        EXPECT(StarterOwnership_IsOwnedSpecies(line[i]));
    }
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_CHIMCHAR));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_INFERNAPE_ANCESTRAL));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_PIPLUP));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_EMPOLEON_ANCESTRAL));
}

TEST("Starter ownership: Chimchar line recognizes both evolutions and Ancestral Infernape")
{
    static const enum Species line[] = {
        SPECIES_CHIMCHAR,
        SPECIES_MONFERNO,
        SPECIES_INFERNAPE,
        SPECIES_INFERNAPE_ANCESTRAL,
    };
    SetNewSystemSave(1);

    EXPECT_EQ(GetBaseSpecies(SPECIES_INFERNAPE_ANCESTRAL), SPECIES_INFERNAPE);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_CHIMCHAR);
    for (u32 i = 0; i < ARRAY_COUNT(line); i++)
    {
        EXPECT_EQ(StarterOwnership_GetLineForSpecies(line[i]), STARTER_LINE_CHIMCHAR);
        EXPECT(StarterOwnership_IsOwnedSpecies(line[i]));
    }
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TURTWIG));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TORTERRA_ANCESTRAL));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_PIPLUP));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_EMPOLEON_ANCESTRAL));
}

TEST("Starter ownership: Piplup line recognizes both evolutions and Ancestral Empoleon")
{
    static const enum Species line[] = {
        SPECIES_PIPLUP,
        SPECIES_PRINPLUP,
        SPECIES_EMPOLEON,
        SPECIES_EMPOLEON_ANCESTRAL,
    };
    SetNewSystemSave(2);

    EXPECT_EQ(GetBaseSpecies(SPECIES_EMPOLEON_ANCESTRAL), SPECIES_EMPOLEON);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_PIPLUP);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_PIPLUP);
    for (u32 i = 0; i < ARRAY_COUNT(line); i++)
    {
        EXPECT_EQ(StarterOwnership_GetLineForSpecies(line[i]), STARTER_LINE_PIPLUP);
        EXPECT(StarterOwnership_IsOwnedSpecies(line[i]));
    }
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TURTWIG));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TORTERRA_ANCESTRAL));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_CHIMCHAR));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_INFERNAPE_ANCESTRAL));
}

TEST("Starter ownership: new Sinnoh save is classified NEW_SINNOH")
{
    SetNewSystemSave(1);

    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT(StarterOwnership_IsNewSystem());
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetLegacyStarterSpecies(), SPECIES_NONE);
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TURTWIG));
    EXPECT(StarterOwnership_IsOwnedSpecies(SPECIES_MONFERNO));
}

TEST("Starter ownership: existing Hoenn save is LEGACY_HOENN and never NEW_SINNOH")
{
    ResetStarterTestState();
    FlagSet(FLAG_SYS_POKEMON_GET);
    VarSet(VAR_STARTER_MON, 0);
    CreatePartySpecies(SPECIES_TREECKO);

    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
    EXPECT(!StarterOwnership_IsNewSystem());
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_NONE);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_TREECKO);
    EXPECT_EQ(StarterOwnership_GetLegacyStarterSpecies(), SPECIES_TREECKO);
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TURTWIG));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_GROTLE));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TORTERRA));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TORTERRA_ANCESTRAL));
    EXPECT(IsStarterInParty());

    ResetStarterTestState();
    VarSet(VAR_STARTER_MON, 0);
    CreatePartySpecies(SPECIES_TREECKO);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);

    ResetStarterTestState();
    FlagSet(FLAG_SYS_POKEMON_GET);
    VarSet(VAR_STARTER_MON, 0);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
}

TEST("Starter ownership: legacy VAR_STARTER_MON values are not reinterpreted as Sinnoh")
{
    static const u16 selections[] = {0, 1, 2};
    static const enum Species hoennStarters[] = {SPECIES_TREECKO, SPECIES_TORCHIC, SPECIES_MUDKIP};
    static const enum Species sinnohStarters[] = {SPECIES_TURTWIG, SPECIES_CHIMCHAR, SPECIES_PIPLUP};

    for (u32 i = 0; i < ARRAY_COUNT(selections); i++)
    {
        ResetStarterTestState();
        FlagSet(FLAG_SYS_POKEMON_GET);
        VarSet(VAR_STARTER_MON, selections[i]);
        CreatePartySpecies(hoennStarters[i]);

        EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
        EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
        EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), hoennStarters[i]);
        EXPECT_EQ(StarterOwnership_GetLegacyStarterSpecies(), hoennStarters[i]);
        EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_NONE);
        EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_NONE);
        EXPECT(!StarterOwnership_IsOwnedSpecies(sinnohStarters[i]));
        EXPECT(!StarterOwnership_IsOwnedSpecies(hoennStarters[i]));
        EXPECT(IsStarterInParty());
    }
}

TEST("Starter ownership: ambiguous or uninitialized saves fail safely as UNKNOWN")
{
    ResetStarterTestState();
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_NONE);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_NONE);
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_TURTWIG));
    EXPECT(!IsStarterInParty());

    ResetStarterTestState();
    VarSet(VAR_STARTER_MON, 3);
    StarterOwnership_SetNewSystemMarker();
    CreatePartySpecies(SPECIES_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_NONE);
    EXPECT(!IsStarterInParty());

    ResetStarterTestState();
    FlagSet(FLAG_SYS_POKEMON_GET);
    VarSet(VAR_STARTER_MON, 3);
    CreatePartySpecies(SPECIES_TREECKO);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_NONE);
    EXPECT(!IsStarterInParty());
}

TEST("Starter ownership: normal new game clears marker and sets it after starter selection")
{
    ResetStarterTestState();
    FlagSet(FLAG_SYSTEM_NEW_SINNOH);
    VarSet(VAR_STARTER_MON, 2);

    NewGameInitData();

    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT(!IsStarterInParty());

    BattleSetup_GiveStarter(0);

    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_TURTWIG);
    EXPECT(IsStarterInParty());
}

TEST("Starter ownership: quickstart reaches new-game init and sets marker after selection")
{
    MainCallback savedCallback1 = gMain.callback1;
    MainCallback savedCallback2 = gMain.callback2;

    ResetStarterTestState();
    FlagSet(FLAG_SYSTEM_NEW_SINNOH);
    VarSet(VAR_STARTER_MON, 1);

    ResetPaletteFade();
    Quickstart();
    EXPECT(gMain.callback2 != savedCallback2);

    gPaletteFade.active = FALSE;
    gMain.callback2();
    EXPECT_EQ(gMain.callback2, CB2_NewGame);

    NewGameInitData();
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);

    BattleSetup_GiveStarter(2);
    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_PIPLUP);
    EXPECT(IsStarterInParty());

    SetMainCallback2(savedCallback2);
    gMain.callback1 = savedCallback1;
    ResetPaletteFade();
    ZeroPlayerPartyMons();
}

TEST("Starter ownership: save and reload preserves NEW_SINNOH classification")
{
    struct SaveBlock1 *saved;

    ResetStarterTestState();
    BattleSetup_GiveStarter(1);
    SavePlayerParty();

    saved = AllocZeroed(sizeof(struct SaveBlock1));
    memcpy(saved, gSaveBlock1Ptr, sizeof(struct SaveBlock1));
    ClearSav1();
    ZeroPlayerPartyMons();
    memcpy(gSaveBlock1Ptr, saved, sizeof(struct SaveBlock1));
    LoadPlayerParty();
    Free(saved);

    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(VarGet(VAR_STARTER_MON), 1);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_CHIMCHAR);
    EXPECT_EQ(gPartiesCount[B_TRAINER_PLAYER], 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_CHIMCHAR);
    EXPECT(IsStarterInParty());
}

TEST("Starter ownership: save and reload preserves LEGACY_HOENN classification")
{
    struct SaveBlock1 *saved;

    ResetStarterTestState();
    FlagSet(FLAG_SYS_POKEMON_GET);
    VarSet(VAR_STARTER_MON, 2);
    CreatePartySpecies(SPECIES_MUDKIP);
    SavePlayerParty();

    saved = AllocZeroed(sizeof(struct SaveBlock1));
    memcpy(saved, gSaveBlock1Ptr, sizeof(struct SaveBlock1));
    ClearSav1();
    ZeroPlayerPartyMons();
    memcpy(gSaveBlock1Ptr, saved, sizeof(struct SaveBlock1));
    LoadPlayerParty();
    Free(saved);

    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(VarGet(VAR_STARTER_MON), 2);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_MUDKIP);
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_PIPLUP));
    EXPECT(IsStarterInParty());
}

TEST("Starter ownership: IsStarterInParty recognizes new stages and Ancestral forms, legacy base only")
{
    static const enum Species turtwigLine[] = {
        SPECIES_TURTWIG, SPECIES_GROTLE, SPECIES_TORTERRA, SPECIES_TORTERRA_ANCESTRAL,
    };
    static const enum Species chimcharLine[] = {
        SPECIES_CHIMCHAR, SPECIES_MONFERNO, SPECIES_INFERNAPE, SPECIES_INFERNAPE_ANCESTRAL,
    };
    static const enum Species piplupLine[] = {
        SPECIES_PIPLUP, SPECIES_PRINPLUP, SPECIES_EMPOLEON, SPECIES_EMPOLEON_ANCESTRAL,
    };

    SetNewSystemSave(0);
    for (u32 i = 0; i < ARRAY_COUNT(turtwigLine); i++)
    {
        CreatePartySpecies(turtwigLine[i]);
        EXPECT(IsStarterInParty());
    }
    CreatePartySpecies(SPECIES_CHIMCHAR);
    EXPECT(!IsStarterInParty());

    SetNewSystemSave(1);
    for (u32 i = 0; i < ARRAY_COUNT(chimcharLine); i++)
    {
        CreatePartySpecies(chimcharLine[i]);
        EXPECT(IsStarterInParty());
    }

    SetNewSystemSave(2);
    for (u32 i = 0; i < ARRAY_COUNT(piplupLine); i++)
    {
        CreatePartySpecies(piplupLine[i]);
        EXPECT(IsStarterInParty());
    }

    ResetStarterTestState();
    FlagSet(FLAG_SYS_POKEMON_GET);
    VarSet(VAR_STARTER_MON, 0);
    CreatePartySpecies(SPECIES_TREECKO);
    EXPECT(IsStarterInParty());
    CreatePartySpecies(SPECIES_GROVYLE);
    EXPECT(!IsStarterInParty());
    CreatePartySpecies(SPECIES_TURTWIG);
    EXPECT(!IsStarterInParty());
}

TEST("Starter ownership: relic-to-line mapping is exact")
{
    ResetStarterTestState();

    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_INFERNAPE_RELIC), STARTER_LINE_CHIMCHAR);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_TORTERRA_RELIC), STARTER_LINE_TURTWIG);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_EMPOLEON_RELIC), STARTER_LINE_PIPLUP);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_NONE), STARTER_LINE_NONE);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_POTION), STARTER_LINE_NONE);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_RELIC_COPPER), STARTER_LINE_NONE);
}

TEST("Starter ownership: each relic independently recognizes its line without a party")
{
    for (u32 i = 0; i < ARRAY_COUNT(sRelicItems); i++)
    {
        ResetStarterTestState();
        EXPECT(AddBagItem(sRelicItems[i], 1));
        EXPECT(CheckBagHasItem(sRelicItems[i], 1));

        EXPECT_EQ(StarterOwnership_GetLineForRelic(sRelicItems[i]), sRelicLines[i]);
        EXPECT(StarterOwnership_OwnsLine(sRelicLines[i]));
        for (u32 species = 0; species < ARRAY_COUNT(sRelicLineSpecies[i]); species++)
            EXPECT(StarterOwnership_IsOwnedSpecies(sRelicLineSpecies[i][species]));

        for (u32 other = 0; other < ARRAY_COUNT(sRelicItems); other++)
        {
            if (other == i)
                continue;

            EXPECT(!StarterOwnership_OwnsLine(sRelicLines[other]));
            EXPECT(!StarterOwnership_IsOwnedSpecies(sRelicLineSpecies[other][0]));
            EXPECT(!StarterOwnership_IsOwnedSpecies(sRelicLineSpecies[other][3]));
        }

        EXPECT(!IsStarterInParty());
    }
}

TEST("Starter ownership: multiple relics recognize multiple starter lines")
{
    ResetStarterTestState();
    for (u32 i = 0; i < ARRAY_COUNT(sRelicItems); i++)
        EXPECT(AddBagItem(sRelicItems[i], 1));

    for (u32 i = 0; i < ARRAY_COUNT(sRelicItems); i++)
    {
        EXPECT(StarterOwnership_OwnsLine(sRelicLines[i]));
        for (u32 species = 0; species < ARRAY_COUNT(sRelicLineSpecies[i]); species++)
            EXPECT(StarterOwnership_IsOwnedSpecies(sRelicLineSpecies[i][species]));
    }

    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT(!StarterOwnership_IsNewSystem());
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
}

TEST("Starter ownership: new-system save recognizes selected and relic lines without a party")
{
    SetNewSystemSave(0);
    EXPECT(StarterOwnership_OwnsLine(STARTER_LINE_TURTWIG));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_CHIMCHAR));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_INFERNAPE_ANCESTRAL));
    EXPECT(!IsStarterInParty());

    EXPECT(AddBagItem(ITEM_INFERNAPE_RELIC, 1));

    EXPECT(StarterOwnership_OwnsLine(STARTER_LINE_TURTWIG));
    EXPECT(StarterOwnership_OwnsLine(STARTER_LINE_CHIMCHAR));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_PIPLUP));
    EXPECT(StarterOwnership_IsOwnedSpecies(SPECIES_TORTERRA_ANCESTRAL));
    EXPECT(StarterOwnership_IsOwnedSpecies(SPECIES_INFERNAPE_ANCESTRAL));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_EMPOLEON_ANCESTRAL));
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_TURTWIG);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_TURTWIG);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_TURTWIG);
    EXPECT(!IsStarterInParty());
}

TEST("Starter ownership: relic-owned line is recognized for party ownership checks")
{
    SetNewSystemSave(0);
    CreatePartySpecies(SPECIES_MONFERNO);
    EXPECT(!IsStarterInParty());
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_MONFERNO));

    EXPECT(AddBagItem(ITEM_INFERNAPE_RELIC, 1));

    EXPECT(StarterOwnership_IsOwnedSpecies(SPECIES_MONFERNO));
    EXPECT(StarterOwnership_IsOwnedSpecies(SPECIES_INFERNAPE_ANCESTRAL));
    EXPECT(IsStarterInParty());
}

TEST("Starter ownership: no party and no relic does not claim another line")
{
    SetNewSystemSave(0);
    EXPECT(StarterOwnership_OwnsLine(STARTER_LINE_TURTWIG));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_CHIMCHAR));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_PIPLUP));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_CHIMCHAR));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_INFERNAPE_ANCESTRAL));
    EXPECT(!StarterOwnership_IsOwnedSpecies(SPECIES_EMPOLEON));

    ResetStarterTestState();
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_TURTWIG));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_CHIMCHAR));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_PIPLUP));
}

TEST("Starter ownership: legacy save keeps Hoenn classification when it has a relic")
{
    ResetStarterTestState();
    FlagSet(FLAG_SYS_POKEMON_GET);
    VarSet(VAR_STARTER_MON, 0);
    CreatePartySpecies(SPECIES_TREECKO);
    EXPECT(AddBagItem(ITEM_INFERNAPE_RELIC, 1));

    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
    EXPECT(!StarterOwnership_IsNewSystem());
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_NONE);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_TREECKO);
    EXPECT_EQ(StarterOwnership_GetLegacyStarterSpecies(), SPECIES_TREECKO);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_INFERNAPE_RELIC), STARTER_LINE_CHIMCHAR);
    EXPECT(StarterOwnership_OwnsLine(STARTER_LINE_CHIMCHAR));
    EXPECT(!StarterOwnership_OwnsLine(STARTER_LINE_TURTWIG));
    EXPECT(IsStarterInParty());

    CreatePartySpecies(SPECIES_CHIMCHAR);
    EXPECT(!IsStarterInParty());
}

TEST("Starter ownership: unknown save stays UNKNOWN with a relic and keeps the flag clear")
{
    ResetStarterTestState();
    EXPECT(AddBagItem(ITEM_EMPOLEON_RELIC, 1));

    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT(!StarterOwnership_IsNewSystem());
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT_EQ(StarterOwnership_GetOwnedLine(), STARTER_LINE_NONE);
    EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(StarterOwnership_GetLineForRelic(ITEM_EMPOLEON_RELIC), STARTER_LINE_PIPLUP);
    EXPECT(StarterOwnership_OwnsLine(STARTER_LINE_PIPLUP));
    EXPECT(!IsStarterInParty());
}
