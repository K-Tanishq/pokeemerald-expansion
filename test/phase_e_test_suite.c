#include "global.h"

#if !IS_FRLG

#include "battle.h"
#include "battle_setup.h"
#include "data.h"
#include "difficulty.h"
#include "event_data.h"
#include "field_specials.h"
#include "load_save.h"
#include "overworld.h"
#include "phase_e_test_suite.h"
#include "pokemon.h"
#include "script.h"
#include "starter_ownership.h"
#include "string_util.h"
#include "test/test.h"
#include "third_trainer.h"
#include "constants/characters.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/maps.h"
#include "constants/opponents.h"
#include "constants/species.h"
#include "constants/vars.h"

extern void GetRivalSonDaughterString(void);

static const u8 sSonText[] = _("son");
static const u8 sDaughterText[] = _("daughter");
static const u8 sErrorUnknownTest[] = _("Phase E setup failed:\nunknown test ID.");

static const u16 sThirdTrainerIds[] =
{
    TRAINER_THIRD_TRAINER_MALE_TURTWIG,
    TRAINER_THIRD_TRAINER_MALE_CHIMCHAR,
    TRAINER_THIRD_TRAINER_MALE_PIPLUP,
    TRAINER_THIRD_TRAINER_FEMALE_TURTWIG,
    TRAINER_THIRD_TRAINER_FEMALE_CHIMCHAR,
    TRAINER_THIRD_TRAINER_FEMALE_PIPLUP,
};

static const u16 sRivalIds[5][6] =
{
    {
        TRAINER_BRENDAN_ROUTE_103_MUDKIP,
        TRAINER_BRENDAN_ROUTE_103_TREECKO,
        TRAINER_BRENDAN_ROUTE_103_TORCHIC,
        TRAINER_MAY_ROUTE_103_MUDKIP,
        TRAINER_MAY_ROUTE_103_TREECKO,
        TRAINER_MAY_ROUTE_103_TORCHIC,
    },
    {
        TRAINER_BRENDAN_RUSTBORO_TREECKO,
        TRAINER_BRENDAN_RUSTBORO_MUDKIP,
        TRAINER_BRENDAN_RUSTBORO_TORCHIC,
        TRAINER_MAY_RUSTBORO_MUDKIP,
        TRAINER_MAY_RUSTBORO_TREECKO,
        TRAINER_MAY_RUSTBORO_TORCHIC,
    },
    {
        TRAINER_BRENDAN_ROUTE_110_MUDKIP,
        TRAINER_BRENDAN_ROUTE_110_TREECKO,
        TRAINER_BRENDAN_ROUTE_110_TORCHIC,
        TRAINER_MAY_ROUTE_110_MUDKIP,
        TRAINER_MAY_ROUTE_110_TREECKO,
        TRAINER_MAY_ROUTE_110_TORCHIC,
    },
    {
        TRAINER_BRENDAN_ROUTE_119_MUDKIP,
        TRAINER_BRENDAN_ROUTE_119_TREECKO,
        TRAINER_BRENDAN_ROUTE_119_TORCHIC,
        TRAINER_MAY_ROUTE_119_MUDKIP,
        TRAINER_MAY_ROUTE_119_TREECKO,
        TRAINER_MAY_ROUTE_119_TORCHIC,
    },
    {
        TRAINER_BRENDAN_LILYCOVE_MUDKIP,
        TRAINER_BRENDAN_LILYCOVE_TREECKO,
        TRAINER_BRENDAN_LILYCOVE_TORCHIC,
        TRAINER_MAY_LILYCOVE_MUDKIP,
        TRAINER_MAY_LILYCOVE_TREECKO,
        TRAINER_MAY_LILYCOVE_TORCHIC,
    },
};

static const u16 sNewStarterSpecies[3][3] =
{
    { SPECIES_TURTWIG, SPECIES_GROTLE, SPECIES_TORTERRA },
    { SPECIES_CHIMCHAR, SPECIES_MONFERNO, SPECIES_INFERNAPE },
    { SPECIES_PIPLUP, SPECIES_PRINPLUP, SPECIES_EMPOLEON },
};

static const u16 sLegacyStarterSpecies[3] =
{
    SPECIES_TREECKO, SPECIES_GROVYLE, SPECIES_SCEPTILE,
};

static void ResetPhaseETestState(void)
{
    InitEventData();
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
    ZeroPlayerPartyMons();
    gSaveBlock2Ptr->playerGender = MALE;
    VarSet(VAR_STARTER_MON, 0);
    gStringVar1[0] = EOS;
    gFieldCallback2 = NULL;
}

static void ExpectNoError(void)
{
    EXPECT_EQ(gStringVar1[0], EOS);
}

static void ExpectNewCommon(const struct PhaseETestConfig *config)
{
    EXPECT(FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT(FlagGet(FLAG_SYS_POKEMON_GET));
    EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));
    EXPECT_EQ(gSaveBlock2Ptr->playerGender, config->gender);
    EXPECT_EQ(VarGet(VAR_STARTER_MON), config->starter);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(CalculatePlayerPartyCount(), 3);

    for (u32 i = 0; i < 3; i++)
    {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES),
                  sNewStarterSpecies[config->starter][i]);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL),
                  PHASE_E_TEST_PARTY_LEVEL);
    }
}

static void ExpectLegacyCommon(const struct PhaseETestConfig *config)
{
    EXPECT(!FlagGet(FLAG_SYSTEM_NEW_SINNOH));
    EXPECT(FlagGet(FLAG_SYS_POKEMON_GET));
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));
    EXPECT_EQ(gSaveBlock2Ptr->playerGender, config->gender);
    EXPECT_EQ(VarGet(VAR_STARTER_MON), 0);
    EXPECT_EQ(StarterOwnership_GetSystem(), STARTER_SYSTEM_LEGACY_HOENN);
    EXPECT_EQ(StarterOwnership_GetBaseStarterSpecies(), SPECIES_TREECKO);
    EXPECT_EQ(StarterOwnership_GetLegacyStarterSpecies(), SPECIES_TREECKO);
    EXPECT_EQ(CalculatePlayerPartyCount(), 3);

    for (u32 i = 0; i < 3; i++)
    {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES),
                  sLegacyStarterSpecies[i]);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_LEVEL),
                  PHASE_E_TEST_PARTY_LEVEL);
    }

    EXPECT_EQ(ThirdTrainer_GetCounterStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(ThirdTrainer_GetBattleTrainerId(), TRAINER_NONE);
}

TEST("Phase E test suite: all 26 entries have valid configuration")
{
    EXPECT_EQ(PhaseETestSuite_GetCount(), PHASE_E_TEST_COUNT);
    EXPECT_EQ(PHASE_E_TEST_COUNT, 26);
    EXPECT(PhaseETestSuite_GetConfig(PHASE_E_TEST_COUNT) == NULL);

    for (u32 i = 0; i < PHASE_E_TEST_COUNT; i++)
    {
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(i);

        EXPECT(config != NULL);
        if (config == NULL)
            continue;
        EXPECT(config->map != MAP_UNDEFINED);
        EXPECT(config->starter < 3);
        EXPECT(config->gender == MALE || config->gender == FEMALE);
        EXPECT(config->facing == DIR_NORTH || config->facing == DIR_SOUTH);
        EXPECT_EQ(config->newSystem, (i != PHASE_E_TEST_LEGACY_MALE && i != PHASE_E_TEST_LEGACY_FEMALE));
    }
}

TEST("Phase E test suite: entries use the planned maps, coordinates and identities")
{
    static const struct {
        u16 map;
        u8 x;
        u8 y;
    } sCameos[5] =
    {
        { MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, 9, 6 },
        { MAP_ROUTE102, 20, 12 },
        { MAP_RUSTBORO_CITY, 20, 40 },
        { MAP_MAUVILLE_CITY, 21, 9 },
        { MAP_LILYCOVE_CITY, 17, 35 },
    };
    static const u8 sBattleStarters[6] = { 0, 1, 2, 0, 1, 2 };
    static const u8 sBattleGenders[6] = { MALE, MALE, MALE, FEMALE, FEMALE, FEMALE };
    static const struct {
        u16 map;
        u8 x;
        u8 y;
        u8 facing;
    } sRivals[5] =
    {
        { MAP_ROUTE103, 10, 4, DIR_NORTH },
        { MAP_RUSTBORO_CITY, 16, 54, DIR_NORTH },
        { MAP_ROUTE110, 34, 57, DIR_NORTH },
        { MAP_ROUTE119, 25, 30, DIR_SOUTH },
        { MAP_LILYCOVE_CITY, 27, 8, DIR_NORTH },
    };

    for (u32 i = 0; i < 5; i++)
    {
        const struct PhaseETestConfig *leaf = PhaseETestSuite_GetConfig(PHASE_E_TEST_LEAF_BIRCHS_LAB + i);
        const struct PhaseETestConfig *red = PhaseETestSuite_GetConfig(PHASE_E_TEST_RED_BIRCHS_LAB + i);

        EXPECT(leaf != NULL);
        EXPECT(red != NULL);
        if (leaf == NULL || red == NULL)
            continue;
        EXPECT_EQ(leaf->kind, PHASE_E_KIND_CAMEO);
        EXPECT_EQ(leaf->gender, MALE);
        EXPECT_EQ(red->kind, PHASE_E_KIND_CAMEO);
        EXPECT_EQ(red->gender, FEMALE);
        EXPECT_EQ(leaf->starter, 0);
        EXPECT_EQ(red->starter, 0);
        EXPECT_EQ(leaf->map, sCameos[i].map);
        EXPECT_EQ(red->map, sCameos[i].map);
        EXPECT_EQ(leaf->x, sCameos[i].x);
        EXPECT_EQ(leaf->y, sCameos[i].y);
        EXPECT_EQ(red->x, sCameos[i].x);
        EXPECT_EQ(red->y, sCameos[i].y);
        EXPECT_EQ(leaf->facing, DIR_NORTH);
        EXPECT_EQ(red->facing, DIR_NORTH);
    }

    const struct PhaseETestConfig *leafBattle = PhaseETestSuite_GetConfig(PHASE_E_TEST_LEAF_LILYCOVE_BATTLE);
    const struct PhaseETestConfig *redBattle = PhaseETestSuite_GetConfig(PHASE_E_TEST_RED_LILYCOVE_BATTLE);
    EXPECT(leafBattle != NULL);
    EXPECT(redBattle != NULL);
    if (leafBattle != NULL && redBattle != NULL)
    {
        EXPECT_EQ(leafBattle->kind, PHASE_E_KIND_THIRD_BATTLE);
        EXPECT_EQ(redBattle->kind, PHASE_E_KIND_THIRD_BATTLE);
        EXPECT_EQ(leafBattle->gender, MALE);
        EXPECT_EQ(redBattle->gender, FEMALE);
        EXPECT_EQ(leafBattle->map, MAP_LILYCOVE_CITY);
        EXPECT_EQ(redBattle->map, MAP_LILYCOVE_CITY);
        EXPECT_EQ(leafBattle->x, 17);
        EXPECT_EQ(leafBattle->y, 35);
        EXPECT_EQ(redBattle->x, 17);
        EXPECT_EQ(redBattle->y, 35);
    }

    for (u32 i = 0; i < 6; i++)
    {
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(PHASE_E_TEST_MALE_TURTWIG_BATTLE + i);

        EXPECT(config != NULL);
        if (config == NULL)
            continue;
        EXPECT_EQ(config->kind, PHASE_E_KIND_THIRD_BATTLE);
        EXPECT_EQ(config->gender, sBattleGenders[i]);
        EXPECT_EQ(config->starter, sBattleStarters[i]);
        EXPECT_EQ(config->map, MAP_LILYCOVE_CITY);
        EXPECT_EQ(config->x, 17);
        EXPECT_EQ(config->y, 35);
        EXPECT_EQ(config->facing, DIR_NORTH);
    }

    for (u32 group = 0; group < 5; group++)
    {
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(PHASE_E_TEST_RIVAL_ROUTE103 + group);

        EXPECT(config != NULL);
        if (config == NULL)
            continue;
        EXPECT_EQ(config->kind, PHASE_E_KIND_RIVAL);
        EXPECT_EQ(config->gender, MALE);
        EXPECT_EQ(config->starter, 0);
        EXPECT_EQ(config->map, sRivals[group].map);
        EXPECT_EQ(config->x, sRivals[group].x);
        EXPECT_EQ(config->y, sRivals[group].y);
        EXPECT_EQ(config->facing, sRivals[group].facing);
    }

    const struct PhaseETestConfig *mother = PhaseETestSuite_GetConfig(PHASE_E_TEST_MOTHER_NEW_SYSTEM);
    EXPECT(mother != NULL);
    if (mother != NULL)
    {
        EXPECT_EQ(mother->kind, PHASE_E_KIND_MOTHER);
        EXPECT_EQ(mother->gender, MALE);
        EXPECT_EQ(mother->starter, 0);
        EXPECT(mother->newSystem);
        EXPECT_EQ(mother->map, MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F);
        EXPECT_EQ(mother->x, 2);
        EXPECT_EQ(mother->y, 8);
    }

    const struct PhaseETestConfig *legacyMale = PhaseETestSuite_GetConfig(PHASE_E_TEST_LEGACY_MALE);
    const struct PhaseETestConfig *legacyFemale = PhaseETestSuite_GetConfig(PHASE_E_TEST_LEGACY_FEMALE);
    EXPECT(legacyMale != NULL);
    EXPECT(legacyFemale != NULL);
    if (legacyMale != NULL && legacyFemale != NULL)
    {
        EXPECT_EQ(legacyMale->kind, PHASE_E_KIND_LEGACY);
        EXPECT_EQ(legacyFemale->kind, PHASE_E_KIND_LEGACY);
        EXPECT_EQ(legacyMale->gender, MALE);
        EXPECT_EQ(legacyFemale->gender, FEMALE);
        EXPECT_EQ(legacyMale->starter, 0);
        EXPECT_EQ(legacyFemale->starter, 0);
        EXPECT(!legacyMale->newSystem);
        EXPECT(!legacyFemale->newSystem);
        EXPECT_EQ(legacyMale->map, MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F);
        EXPECT_EQ(legacyMale->x, 2);
        EXPECT_EQ(legacyMale->y, 8);
        EXPECT_EQ(legacyFemale->map, MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_1F);
        EXPECT_EQ(legacyFemale->x, 8);
        EXPECT_EQ(legacyFemale->y, 8);
    }
}

TEST("Phase E test suite: Leaf and Red cameo tests apply new-system state and visibility")
{
    static const u32 sCameoIds[10] =
    {
        PHASE_E_TEST_LEAF_BIRCHS_LAB,
        PHASE_E_TEST_LEAF_ROUTE102,
        PHASE_E_TEST_LEAF_RUSTBORO,
        PHASE_E_TEST_LEAF_MAUVILLE,
        PHASE_E_TEST_LEAF_LILYCOVE,
        PHASE_E_TEST_RED_BIRCHS_LAB,
        PHASE_E_TEST_RED_ROUTE102,
        PHASE_E_TEST_RED_RUSTBORO,
        PHASE_E_TEST_RED_MAUVILLE,
        PHASE_E_TEST_RED_LILYCOVE,
    };

    for (u32 i = 0; i < ARRAY_COUNT(sCameoIds); i++)
    {
        u32 testId = sCameoIds[i];
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(testId);

        ResetPhaseETestState();
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
        FlagSet(FLAG_HIDE_THIRD_TRAINER_CAMEO);
        VarSet(VAR_STARTER_MON, 2);
        gSaveBlock2Ptr->playerGender = (config->gender == MALE) ? FEMALE : MALE;

        EXPECT(PhaseETestSuite_Apply(testId));
        ExpectNoError();
        ExpectNewCommon(config);
        EXPECT_EQ(ThirdTrainer_GetOverworldGfxId(),
                  (config->gender == MALE) ? OBJ_EVENT_GFX_LEAF : OBJ_EVENT_GFX_RED);
        ThirdTrainer_SetupCameo();
        EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));

        if (config->area == PHASE_E_AREA_BIRCHS_LAB)
            EXPECT_EQ(VarGet(VAR_BIRCH_LAB_STATE), 3);
        if (config->area == PHASE_E_AREA_RUSTBORO)
            EXPECT_EQ(VarGet(VAR_RUSTBORO_CITY_STATE), 8);
    }
}

TEST("Phase E test suite: Lilycove battle tests reset all identity and starter combinations")
{
    static const u32 sBattleIds[8] =
    {
        PHASE_E_TEST_LEAF_LILYCOVE_BATTLE,
        PHASE_E_TEST_RED_LILYCOVE_BATTLE,
        PHASE_E_TEST_MALE_TURTWIG_BATTLE,
        PHASE_E_TEST_MALE_CHIMCHAR_BATTLE,
        PHASE_E_TEST_MALE_PIPLUP_BATTLE,
        PHASE_E_TEST_FEMALE_TURTWIG_BATTLE,
        PHASE_E_TEST_FEMALE_CHIMCHAR_BATTLE,
        PHASE_E_TEST_FEMALE_PIPLUP_BATTLE,
    };
    static const enum Species sExpectedMiddle[3] = { SPECIES_PRINPLUP, SPECIES_GROTLE, SPECIES_MONFERNO };

    for (u32 i = 0; i < ARRAY_COUNT(sBattleIds); i++)
    {
        u32 testId = sBattleIds[i];
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(testId);
        u16 expectedTrainerId = (config->gender == FEMALE
            ? TRAINER_THIRD_TRAINER_FEMALE_TURTWIG
            : TRAINER_THIRD_TRAINER_MALE_TURTWIG) + config->starter;

        ResetPhaseETestState();
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
        FlagSet(FLAG_HIDE_THIRD_TRAINER_BATTLE);
        for (u32 j = 0; j < ARRAY_COUNT(sThirdTrainerIds); j++)
            SetTrainerFlag(sThirdTrainerIds[j]);

        EXPECT(PhaseETestSuite_Apply(testId));
        ExpectNoError();
        ExpectNewCommon(config);
        EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));
        for (u32 j = 0; j < ARRAY_COUNT(sThirdTrainerIds); j++)
            EXPECT(!HasTrainerBeenFought(sThirdTrainerIds[j]));
        EXPECT_EQ(ThirdTrainer_GetBattleTrainerId(), expectedTrainerId);
        EXPECT_EQ(gSpecialVar_Result, expectedTrainerId);

        const struct Trainer *trainer = GetTrainerStructFromId(expectedTrainerId);
        EXPECT(trainer != NULL);
        if (trainer != NULL)
        {
            EXPECT_EQ((u32)trainer->partySize, 3);
            EXPECT_EQ(trainer->party[0].species, SPECIES_SWELLOW);
            EXPECT_EQ(trainer->party[1].species, SPECIES_LINOONE);
            EXPECT_EQ(trainer->party[2].species, sExpectedMiddle[config->starter]);
        }
    }
}

TEST("Phase E test suite: Blue rival tests reset only the selected encounter")
{
    for (u32 group = 0; group < 5; group++)
    {
        u32 testId = PHASE_E_TEST_RIVAL_ROUTE103 + group;
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(testId);

        ResetPhaseETestState();
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
        VarSet(VAR_STARTER_MON, 2);

        for (u32 g = 0; g < 5; g++)
            for (u32 j = 0; j < 6; j++)
                SetTrainerFlag(sRivalIds[g][j]);

        FlagSet(FLAG_HIDE_ROUTE_103_RIVAL);
        FlagSet(FLAG_DEFEATED_RIVAL_ROUTE103);
        VarSet(VAR_OLDALE_RIVAL_STATE, 1);
        FlagClear(FLAG_HIDE_OLDALE_TOWN_RIVAL);

        VarSet(VAR_RUSTBORO_CITY_STATE, 8);
        FlagSet(FLAG_HIDE_RUSTBORO_CITY_RIVAL);
        FlagSet(FLAG_MET_RIVAL_RUSTBORO);
        FlagSet(FLAG_DEFEATED_RIVAL_RUSTBORO);

        VarSet(VAR_ROUTE110_STATE, 1);
        VarSet(VAR_CYCLING_CHALLENGE_STATE, 1);
        FlagSet(FLAG_HIDE_ROUTE_110_RIVAL);
        FlagClear(FLAG_HIDE_ROUTE_110_RIVAL_ON_BIKE);

        VarSet(VAR_ROUTE119_STATE, 1);
        FlagClear(FLAG_HIDE_ROUTE_119_RIVAL);
        FlagClear(FLAG_HIDE_ROUTE_119_RIVAL_ON_BIKE);

        FlagSet(FLAG_HIDE_LILYCOVE_CITY_RIVAL);
        FlagSet(FLAG_MET_RIVAL_LILYCOVE);
        FlagSet(FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE);

        EXPECT(PhaseETestSuite_Apply(testId));
        ExpectNoError();
        ExpectNewCommon(config);

        for (u32 j = 0; j < 6; j++)
            EXPECT(!HasTrainerBeenFought(sRivalIds[group][j]));
        for (u32 g = 0; g < 5; g++)
        {
            if (g == group)
                continue;
            for (u32 j = 0; j < 6; j++)
                EXPECT(HasTrainerBeenFought(sRivalIds[g][j]));
        }

        switch (group)
        {
        case 0:
            EXPECT(!FlagGet(FLAG_HIDE_ROUTE_103_RIVAL));
            EXPECT(!FlagGet(FLAG_DEFEATED_RIVAL_ROUTE103));
            EXPECT_EQ(VarGet(VAR_OLDALE_RIVAL_STATE), 0);
            EXPECT(FlagGet(FLAG_HIDE_OLDALE_TOWN_RIVAL));
            break;
        case 1:
            EXPECT_EQ(VarGet(VAR_RUSTBORO_CITY_STATE), 7);
            EXPECT(!FlagGet(FLAG_HIDE_RUSTBORO_CITY_RIVAL));
            EXPECT(!FlagGet(FLAG_MET_RIVAL_RUSTBORO));
            EXPECT(!FlagGet(FLAG_DEFEATED_RIVAL_RUSTBORO));
            break;
        case 2:
            EXPECT_EQ(VarGet(VAR_ROUTE110_STATE), 0);
            EXPECT_EQ(VarGet(VAR_CYCLING_CHALLENGE_STATE), 0);
            EXPECT(!FlagGet(FLAG_HIDE_ROUTE_110_RIVAL));
            EXPECT(FlagGet(FLAG_HIDE_ROUTE_110_RIVAL_ON_BIKE));
            break;
        case 3:
            EXPECT_EQ(VarGet(VAR_ROUTE119_STATE), 0);
            EXPECT(FlagGet(FLAG_HIDE_ROUTE_119_RIVAL));
            EXPECT(FlagGet(FLAG_HIDE_ROUTE_119_RIVAL_ON_BIKE));
            break;
        case 4:
            EXPECT(!FlagGet(FLAG_HIDE_LILYCOVE_CITY_RIVAL));
            EXPECT(!FlagGet(FLAG_MET_RIVAL_LILYCOVE));
            EXPECT(!FlagGet(FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE));
            break;
        }
    }
}

TEST("Phase E test suite: Blue's mother test configures the new-system scene")
{
    const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(PHASE_E_TEST_MOTHER_NEW_SYSTEM);

    ResetPhaseETestState();
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    gSaveBlock2Ptr->playerGender = FEMALE;
    VarSet(VAR_STARTER_MON, 2);
    VarSet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 2);
    VarSet(VAR_LITTLEROOT_HOUSES_STATE_MAY, 1);
    FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM);
    FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM);
    FlagSet(FLAG_MET_RIVAL_MOM);

    EXPECT(PhaseETestSuite_Apply(PHASE_E_TEST_MOTHER_NEW_SYSTEM));
    ExpectNoError();
    ExpectNewCommon(config);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_INTRO_STATE), 7);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN), 1);
    EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY), 2);
    EXPECT(!FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM));
    EXPECT(FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM));
    EXPECT(!FlagGet(FLAG_MET_RIVAL_MOM));

    GetRivalSonDaughterString();
    EXPECT_EQ(StringCompare(gStringVar1, sDaughterText), 0);
}

TEST("Phase E test suite: legacy Hoenn tests keep Hoenn starters and hide third-trainer cameos")
{
    static const u32 sLegacyIds[2] = { PHASE_E_TEST_LEGACY_MALE, PHASE_E_TEST_LEGACY_FEMALE };

    for (u32 i = 0; i < ARRAY_COUNT(sLegacyIds); i++)
    {
        u32 testId = sLegacyIds[i];
        const struct PhaseETestConfig *config = PhaseETestSuite_GetConfig(testId);

        ResetPhaseETestState();
        FlagSet(FLAG_SYSTEM_NEW_SINNOH);
        FlagClear(FLAG_HIDE_THIRD_TRAINER_CAMEO);
        FlagClear(FLAG_HIDE_THIRD_TRAINER_BATTLE);
        FlagSet(FLAG_HIDE_ROUTE_103_RIVAL);
        FlagSet(FLAG_DEFEATED_RIVAL_ROUTE103);
        for (u32 j = 0; j < 6; j++)
            SetTrainerFlag(sRivalIds[0][j]);
        VarSet(VAR_STARTER_MON, 2);
        gSaveBlock2Ptr->playerGender = (config->gender == MALE) ? FEMALE : MALE;

        EXPECT(PhaseETestSuite_Apply(testId));
        ExpectNoError();
        ExpectLegacyCommon(config);

        EXPECT(FlagGet(FLAG_RESCUED_BIRCH));
        EXPECT_EQ(VarGet(VAR_ROUTE101_STATE), 3);
        EXPECT_EQ(VarGet(VAR_BIRCH_LAB_STATE), 3);
        EXPECT_EQ(VarGet(VAR_LITTLEROOT_TOWN_STATE), 4);
        EXPECT_EQ(VarGet(VAR_LITTLEROOT_INTRO_STATE), 7);
        EXPECT_EQ(VarGet(VAR_LITTLEROOT_RIVAL_STATE), 4);
        EXPECT_EQ(VarGet(VAR_OLDALE_RIVAL_STATE), 0);
        EXPECT(FlagGet(FLAG_HIDE_OLDALE_TOWN_RIVAL));
        EXPECT(!FlagGet(FLAG_MET_RIVAL_MOM));
        EXPECT(!FlagGet(FLAG_HIDE_ROUTE_103_RIVAL));
        EXPECT(!FlagGet(FLAG_DEFEATED_RIVAL_ROUTE103));
        for (u32 j = 0; j < 6; j++)
            EXPECT(!HasTrainerBeenFought(sRivalIds[0][j]));

        ThirdTrainer_SetupCameo();
        ThirdTrainer_SetupBattle();
        EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));
        EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));

        GetRivalSonDaughterString();
        if (config->gender == MALE)
        {
            EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN), 1);
            EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY), 2);
            EXPECT(!FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM));
            EXPECT(FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM));
            EXPECT_EQ(StringCompare(gStringVar1, sDaughterText), 0);
        }
        else
        {
            EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY), 1);
            EXPECT_EQ(VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN), 2);
            EXPECT(!FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM));
            EXPECT(FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM));
            EXPECT_EQ(StringCompare(gStringVar1, sSonText), 0);
        }
    }
}

TEST("Phase E test suite: existing party is preserved and healed")
{
    u16 hp = 1;

    ResetPhaseETestState();
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_PIKACHU, 7, 0, OTID_STRUCT_PLAYER_ID);
    CalculateMonStats(&gParties[B_TRAINER_PLAYER][0]);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP, &hp);

    EXPECT(PhaseETestSuite_Apply(PHASE_E_TEST_LEAF_ROUTE102));
    ExpectNoError();
    EXPECT_EQ(CalculatePlayerPartyCount(), 1);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_PIKACHU);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_LEVEL), 7);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_HP),
              GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_MAX_HP));
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][1], MON_DATA_SPECIES), SPECIES_NONE);
}

TEST("Phase E test suite: re-running a battle test restores the same initial conditions")
{
    ResetPhaseETestState();
    EXPECT(PhaseETestSuite_Apply(PHASE_E_TEST_LEAF_LILYCOVE_BATTLE));
    ExpectNoError();
    ExpectNewCommon(PhaseETestSuite_GetConfig(PHASE_E_TEST_LEAF_LILYCOVE_BATTLE));

    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    gSaveBlock2Ptr->playerGender = FEMALE;
    VarSet(VAR_STARTER_MON, 2);
    FlagSet(FLAG_HIDE_THIRD_TRAINER_BATTLE);
    for (u32 j = 0; j < ARRAY_COUNT(sThirdTrainerIds); j++)
        SetTrainerFlag(sThirdTrainerIds[j]);

    EXPECT(PhaseETestSuite_Apply(PHASE_E_TEST_LEAF_LILYCOVE_BATTLE));
    ExpectNoError();
    ExpectNewCommon(PhaseETestSuite_GetConfig(PHASE_E_TEST_LEAF_LILYCOVE_BATTLE));
    EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));
    for (u32 j = 0; j < ARRAY_COUNT(sThirdTrainerIds); j++)
        EXPECT(!HasTrainerBeenFought(sThirdTrainerIds[j]));
}

TEST("Phase E test suite: setup failures report a clear error and fail the script result")
{
    struct ScriptContext ctx = {0};

    ResetPhaseETestState();
    EXPECT(!PhaseETestSuite_Apply(PHASE_E_TEST_COUNT));
    EXPECT_EQ(StringCompare(PhaseETestSuite_GetLastError(), sErrorUnknownTest), 0);

    ResetPhaseETestState();
    VarSet(VAR_0x8004, 0xFFFF);
    VarSet(VAR_RESULT, TRUE);
    PhaseETestSuite_ApplyFromScript(&ctx);
    EXPECT_EQ(VarGet(VAR_RESULT), FALSE);
    EXPECT_EQ(StringCompare(PhaseETestSuite_GetLastError(), sErrorUnknownTest), 0);

    ResetPhaseETestState();
    VarSet(VAR_0x8004, PHASE_E_TEST_LEAF_ROUTE102);
    VarSet(VAR_RESULT, FALSE);
    PhaseETestSuite_ApplyFromScript(&ctx);
    EXPECT_EQ(VarGet(VAR_RESULT), TRUE);
    EXPECT_EQ(gStringVar1[0], EOS);
    EXPECT(gFieldCallback2 != NULL);
    gFieldCallback2 = NULL;
}

#endif // !IS_FRLG
