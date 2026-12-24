#include "global.h"

#if !IS_FRLG

#include <string.h>

#include "event_data.h"
#include "field_specials.h"
#include "item.h"
#include "phase_g_test_suite.h"
#include "pokemon.h"
#include "script.h"
#include "starter_ownership.h"
#include "string_util.h"
#include "test/test.h"
#include "constants/characters.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/vars.h"

static const u8 sErrorUnknownTest[] = _("Phase G setup failed:\nunknown test ID.");
static const u8 sErrorPCItem[] = _("Phase G setup failed:\nPC item state did not apply.");

static void ResetPhaseGTestState(void)
{
    u16 heldItem = ITEM_ORAN_BERRY;

    InitEventData();
    ClearBag();
    ZeroPlayerPartyMons();
    memset(gSaveBlock1Ptr->pcItems, 0, sizeof(gSaveBlock1Ptr->pcItems));
    gPartiesCount[B_TRAINER_PLAYER] = 0;
    gSaveBlock1Ptr->playerPartyCount = 0;

    AddBagItem(ITEM_POTION, 3);
    AddPCItem(ITEM_ORAN_BERRY, 2);
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_PIKACHU, 7, 0, OTID_STRUCT_PLAYER_ID);
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM, &heldItem);
    CalculateMonStats(&gParties[B_TRAINER_PLAYER][0]);
    gPartiesCount[B_TRAINER_PLAYER] = 1;

    gStringVar1[0] = EOS;
    gStringVar2[0] = EOS;
    gStringVar3[0] = EOS;
}

static bool32 StringContains(const u8 *haystack, const u8 *needle)
{
    u32 i;
    u32 j;

    if (needle[0] == EOS)
        return TRUE;
    for (i = 0; haystack[i] != EOS; i++)
    {
        for (j = 0; needle[j] != EOS && haystack[i + j] == needle[j]; j++)
            ;
        if (needle[j] == EOS)
            return TRUE;
    }
    return FALSE;
}

static void ExpectContains(const u8 *haystack, const u8 *needle)
{
    EXPECT(StringContains(haystack, needle));
}

static void ExpectOriginalStatePreserved(void)
{
    u16 heldItem;

    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_POTION), 3);
    EXPECT(!CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1));
    EXPECT(!CheckBagHasItem(ITEM_TORTERRA_RELIC, 1));
    EXPECT(!CheckBagHasItem(ITEM_EMPOLEON_RELIC, 1));

    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_PIKACHU);
    heldItem = GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HELD_ITEM);
    EXPECT_EQ(heldItem, ITEM_ORAN_BERRY);

    EXPECT_EQ(CountUsedPCItemSlots(), 1);
    EXPECT(CheckPCHasItem(ITEM_ORAN_BERRY, 2));
    EXPECT(!CheckPCHasItem(ITEM_INFERNAPE_RELIC, 1));
    EXPECT(!CheckPCHasItem(ITEM_TORTERRA_RELIC, 1));
    EXPECT(!CheckPCHasItem(ITEM_EMPOLEON_RELIC, 1));
}

TEST("Phase G test suite: table defines 19 valid scenarios")
{
    u32 i;
    const struct PhaseGTestConfig *config;

    EXPECT_EQ(PhaseGTestSuite_GetCount(), PHASE_G_TEST_COUNT);
    EXPECT_EQ(PhaseGTestSuite_GetCount(), 19);
    EXPECT(PhaseGTestSuite_GetConfig(PHASE_G_TEST_COUNT) == NULL);

    for (i = 0; i < PhaseGTestSuite_GetCount(); i++)
    {
        config = PhaseGTestSuite_GetConfig(i);
        EXPECT(config != NULL);
        EXPECT(config->code != NULL && config->code[0] != EOS);
        EXPECT(config->label != NULL && config->label[0] != EOS);
        EXPECT(config->purpose != NULL && config->purpose[0] != EOS);
        EXPECT(config->system <= PHASE_G_SYSTEM_LEGACY_HOENN);
        EXPECT(config->starter <= 3);
        EXPECT(config->speciesLine >= STARTER_LINE_TURTWIG);
        EXPECT(config->speciesLine <= STARTER_LINE_PIPLUP);
        EXPECT(config->item != ITEM_NONE);
        EXPECT((config->bagRelicMask & ~(PHASE_G_RELIC_BAG_INFERNAPE | PHASE_G_RELIC_BAG_TORTERRA | PHASE_G_RELIC_BAG_EMPOLEON)) == 0);
        EXPECT(config->special <= PHASE_G_SPECIAL_PC_ITEM);
        EXPECT(config->expectedOwnedLine >= STARTER_LINE_NONE);
        EXPECT(config->expectedOwnedLine <= STARTER_LINE_PIPLUP);
        EXPECT(config->expectedMapping >= STARTER_LINE_NONE);
        EXPECT(config->expectedMapping <= STARTER_LINE_PIPLUP);
        EXPECT(config->expectedOwnedMask <= (PHASE_G_OWNS_TURTWIG | PHASE_G_OWNS_CHIMCHAR | PHASE_G_OWNS_PIPLUP));
    }
}

TEST("Phase G test suite: all 19 scenarios pass production checks and restore Bag, party and PC")
{
    u32 i;
    const struct PhaseGTestConfig *config;

    for (i = 0; i < PhaseGTestSuite_GetCount(); i++)
    {
        ResetPhaseGTestState();
        config = PhaseGTestSuite_GetConfig(i);

        EXPECT(PhaseGTestSuite_Apply(i));
        EXPECT_EQ(StarterOwnership_GetSystem(), config->system);

        ExpectContains(gStringVar1, COMPOUND_STRING(": PASS"));
        ExpectContains(gStringVar1, config->code);
        ExpectContains(gStringVar1, config->label);
        ExpectContains(gStringVar1, COMPOUND_STRING("Purpose:"));
        ExpectContains(gStringVar2, COMPOUND_STRING("Setup:"));
        ExpectContains(gStringVar2, COMPOUND_STRING("Save: "));
        ExpectContains(gStringVar2, COMPOUND_STRING("Marker: "));
        ExpectContains(gStringVar2, COMPOUND_STRING("Selected starter: "));
        ExpectContains(gStringVar2, COMPOUND_STRING("Expected:"));
        ExpectContains(gStringVar3, COMPOUND_STRING("Actual:"));
        ExpectContains(gStringVar3, COMPOUND_STRING("Owned starter line: "));
        ExpectContains(gStringVar3, COMPOUND_STRING("Relic line: "));
        ExpectContains(gStringVar3, COMPOUND_STRING("Result: PASS"));
        ExpectContains(gStringVar4, COMPOUND_STRING("Detailed results:"));
        ExpectContains(gStringVar4, COMPOUND_STRING("Save type: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("New-system marker: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Selected starter line: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Owns Piplup line: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Starter in party check: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Ancestral form: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Relics in Bag:"));
        ExpectContains(gStringVar4, COMPOUND_STRING("Tested item in Bag: "));
        ExpectContains(gStringVar4, COMPOUND_STRING("Ownership rules:"));
        ExpectContains(gStringVar4, COMPOUND_STRING("Selected starter line is"));
        ExpectContains(gStringVar4, COMPOUND_STRING("while it is in the Bag"));
        ExpectContains(gStringVar4, COMPOUND_STRING("held by a Pokemon or"));
        ExpectContains(gStringVar4, COMPOUND_STRING("stored in the PC does not count"));

        ExpectOriginalStatePreserved();
    }
}

TEST("Phase G test suite: mapping, multiple relic and no-relic reports use production results")
{
    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_RELIC_INFERNAPE_MAP));
    ExpectContains(gStringVar2, COMPOUND_STRING("Relic line: Chimchar"));
    ExpectContains(gStringVar2, COMPOUND_STRING("Starter line owned: Turtwig"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Piplup line: NO"));

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_ORDINARY_ITEM_MAP));
    ExpectContains(gStringVar2, COMPOUND_STRING("Relic line: None"));
    ExpectContains(gStringVar2, COMPOUND_STRING("Item: Potion"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Ordinary item checked: Potion"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: NO"));

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_TWO_RELICS));
    ExpectContains(gStringVar4, COMPOUND_STRING("Infernape Relic: YES\nTorterra Relic: YES\nEmpoleon Relic: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Piplup line: NO"));
    ExpectContains(gStringVar3, COMPOUND_STRING("Owned starter line: Turtwig"));

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_ALL_RELICS));
    ExpectContains(gStringVar4, COMPOUND_STRING("Infernape Relic: YES\nTorterra Relic: YES\nEmpoleon Relic: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Piplup line: YES"));

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_NO_RELIC_OTHER_LINE));
    ExpectContains(gStringVar4, COMPOUND_STRING("Infernape Relic: NO\nTorterra Relic: NO\nEmpoleon Relic: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Base Chimchar: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Ancestral form: NO"));
}

TEST("Phase G test suite: evolution reports query base, middle, final and Ancestral forms")
{
    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_EVOLUTION_INFERNAPE));
    ExpectContains(gStringVar4, COMPOUND_STRING("Base Chimchar: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Mid Monferno: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Final Infernape: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Ancestral form: YES"));

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_EVOLUTION_TORTERRA));
    ExpectContains(gStringVar4, COMPOUND_STRING("Base Turtwig: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Mid Grotle: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Final Torterra: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Ancestral form: YES"));

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_EVOLUTION_EMPOLEON));
    ExpectContains(gStringVar4, COMPOUND_STRING("Base Piplup: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Mid Prinplup: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Final Empoleon: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Ancestral form: YES"));
}

TEST("Phase G test suite: legacy Hoenn report preserves legacy getters and party behaviour")
{
    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_LEGACY_INFERNAPE));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    ExpectContains(gStringVar4, COMPOUND_STRING("Save type: Legacy Hoenn"));
    ExpectContains(gStringVar4, COMPOUND_STRING("New-system marker: not set"));
    ExpectContains(gStringVar3, COMPOUND_STRING("Owned starter line: None"));
    ExpectContains(gStringVar2, COMPOUND_STRING("Relic line: Chimchar"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Starter in party check: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Legacy base starter: Treecko"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Legacy starter species: Treecko"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Legacy owned starter: None"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Legacy starter in party: NO"));
    ExpectOriginalStatePreserved();
}

TEST("Phase G test suite: unknown save report preserves unknown getters and false party check")
{
    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_UNKNOWN_INFERNAPE));
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_UNKNOWN);
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    ExpectContains(gStringVar4, COMPOUND_STRING("Save type: Unknown"));
    ExpectContains(gStringVar4, COMPOUND_STRING("New-system marker: not set"));
    ExpectContains(gStringVar3, COMPOUND_STRING("Owned starter line: None"));
    ExpectContains(gStringVar2, COMPOUND_STRING("Relic line: Chimchar"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Starter in party check: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owned starter species: None"));
    ExpectOriginalStatePreserved();
}

TEST("Phase G test suite: held and PC relics do not count as Bag ownership")
{
    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_HELD_ITEM_ONLY));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Chimchar line: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Infernape Relic: NO\nTorterra Relic: NO\nEmpoleon Relic: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Held item: Infernape Relic"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Tested item in Bag: NO"));
    ExpectOriginalStatePreserved();

    ResetPhaseGTestState();
    EXPECT(PhaseGTestSuite_Apply(PHASE_G_TEST_PC_ITEM_ONLY));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Turtwig line: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Owns Piplup line: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Infernape Relic: NO\nTorterra Relic: NO\nEmpoleon Relic: NO"));
    ExpectContains(gStringVar4, COMPOUND_STRING("PC item: Torterra Relic"));
    ExpectContains(gStringVar4, COMPOUND_STRING("PC has item: YES"));
    ExpectContains(gStringVar4, COMPOUND_STRING("Bag has item: NO"));
    ExpectOriginalStatePreserved();
}

TEST("Phase G test suite: setup failures report clear errors and fail the script result")
{
    struct ScriptContext ctx = {0};
    u32 item;

    ResetPhaseGTestState();
    EXPECT(!PhaseGTestSuite_Apply(PHASE_G_TEST_COUNT));
    EXPECT_EQ(StringCompare(PhaseGTestSuite_GetLastError(), sErrorUnknownTest), 0);
    ExpectOriginalStatePreserved();

    ResetPhaseGTestState();
    VarSet(VAR_0x8004, 0xFFFF);
    VarSet(VAR_RESULT, TRUE);
    PhaseGTestSuite_ApplyFromScript(&ctx);
    EXPECT_EQ(VarGet(VAR_RESULT), FALSE);
    EXPECT_EQ(StringCompare(PhaseGTestSuite_GetLastError(), sErrorUnknownTest), 0);
    ExpectOriginalStatePreserved();

    ResetPhaseGTestState();
    VarSet(VAR_0x8004, PHASE_G_TEST_RELIC_INFERNAPE_MAP);
    VarSet(VAR_RESULT, FALSE);
    PhaseGTestSuite_ApplyFromScript(&ctx);
    EXPECT_EQ(VarGet(VAR_RESULT), TRUE);
    ExpectContains(gStringVar1, COMPOUND_STRING(": PASS"));
    ExpectOriginalStatePreserved();

    ResetPhaseGTestState();
    for (item = 1; item < ITEM_INFERNAPE_RELIC && CountUsedPCItemSlots() < PC_ITEMS_COUNT; item++)
    {
        if (item == ITEM_ORAN_BERRY || item == ITEM_TORTERRA_RELIC)
            continue;
        AddPCItem(item, 1);
    }
    EXPECT_EQ(CountUsedPCItemSlots(), PC_ITEMS_COUNT);
    EXPECT(!PhaseGTestSuite_Apply(PHASE_G_TEST_PC_ITEM_ONLY));
    EXPECT_EQ(StringCompare(PhaseGTestSuite_GetLastError(), sErrorPCItem), 0);
    EXPECT_EQ(CountUsedPCItemSlots(), PC_ITEMS_COUNT);
    EXPECT(CheckPCHasItem(ITEM_ORAN_BERRY, 2));
    EXPECT(!CheckPCHasItem(ITEM_TORTERRA_RELIC, 1));
    EXPECT_EQ(CountTotalItemQuantityInBag(ITEM_POTION), 3);
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_PIKACHU);
}

#endif // !IS_FRLG
