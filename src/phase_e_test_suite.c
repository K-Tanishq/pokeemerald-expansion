#include "global.h"

#if !IS_FRLG

#include "phase_e_test_suite.h"
#include "battle_setup.h"
#include "event_data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "field_screen_effect.h"
#include "overworld.h"
#include "pokemon.h"
#include "script.h"
#include "script_pokemon_util.h"
#include "starter_ownership.h"
#include "string_util.h"
#include "constants/characters.h"
#include "constants/event_object_movement.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/maps.h"
#include "constants/map_groups.h"
#include "constants/opponents.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/vars.h"

static const u16 sNewStarterParty[3][3] =
{
    { SPECIES_TURTWIG, SPECIES_GROTLE, SPECIES_TORTERRA },
    { SPECIES_CHIMCHAR, SPECIES_MONFERNO, SPECIES_INFERNAPE },
    { SPECIES_PIPLUP, SPECIES_PRINPLUP, SPECIES_EMPOLEON },
};

static const u16 sLegacyStarterParty[3] =
{
    SPECIES_TREECKO, SPECIES_GROVYLE, SPECIES_SCEPTILE,
};

static const u16 sThirdTrainerIds[] =
{
    TRAINER_THIRD_TRAINER_MALE_TURTWIG,
    TRAINER_THIRD_TRAINER_MALE_CHIMCHAR,
    TRAINER_THIRD_TRAINER_MALE_PIPLUP,
    TRAINER_THIRD_TRAINER_FEMALE_TURTWIG,
    TRAINER_THIRD_TRAINER_FEMALE_CHIMCHAR,
    TRAINER_THIRD_TRAINER_FEMALE_PIPLUP,
};

static const u16 sRivalRoute103Ids[] =
{
    TRAINER_BRENDAN_ROUTE_103_MUDKIP,
    TRAINER_BRENDAN_ROUTE_103_TREECKO,
    TRAINER_BRENDAN_ROUTE_103_TORCHIC,
    TRAINER_MAY_ROUTE_103_MUDKIP,
    TRAINER_MAY_ROUTE_103_TREECKO,
    TRAINER_MAY_ROUTE_103_TORCHIC,
};

static const u16 sRivalRustboroIds[] =
{
    TRAINER_BRENDAN_RUSTBORO_TREECKO,
    TRAINER_BRENDAN_RUSTBORO_MUDKIP,
    TRAINER_BRENDAN_RUSTBORO_TORCHIC,
    TRAINER_MAY_RUSTBORO_MUDKIP,
    TRAINER_MAY_RUSTBORO_TREECKO,
    TRAINER_MAY_RUSTBORO_TORCHIC,
};

static const u16 sRivalRoute110Ids[] =
{
    TRAINER_BRENDAN_ROUTE_110_MUDKIP,
    TRAINER_BRENDAN_ROUTE_110_TREECKO,
    TRAINER_BRENDAN_ROUTE_110_TORCHIC,
    TRAINER_MAY_ROUTE_110_MUDKIP,
    TRAINER_MAY_ROUTE_110_TREECKO,
    TRAINER_MAY_ROUTE_110_TORCHIC,
};

static const u16 sRivalRoute119Ids[] =
{
    TRAINER_BRENDAN_ROUTE_119_MUDKIP,
    TRAINER_BRENDAN_ROUTE_119_TREECKO,
    TRAINER_BRENDAN_ROUTE_119_TORCHIC,
    TRAINER_MAY_ROUTE_119_MUDKIP,
    TRAINER_MAY_ROUTE_119_TREECKO,
    TRAINER_MAY_ROUTE_119_TORCHIC,
};

static const u16 sRivalLilycoveIds[] =
{
    TRAINER_BRENDAN_LILYCOVE_MUDKIP,
    TRAINER_BRENDAN_LILYCOVE_TREECKO,
    TRAINER_BRENDAN_LILYCOVE_TORCHIC,
    TRAINER_MAY_LILYCOVE_MUDKIP,
    TRAINER_MAY_LILYCOVE_TREECKO,
    TRAINER_MAY_LILYCOVE_TORCHIC,
};

static const struct PhaseETestConfig sPhaseETests[PHASE_E_TEST_COUNT] =
{
    [PHASE_E_TEST_LEAF_BIRCHS_LAB] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_BIRCHS_LAB,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, .x = 9, .y = 6, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEAF_ROUTE102] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_ROUTE102,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_ROUTE102, .x = 20, .y = 12, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEAF_RUSTBORO] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_RUSTBORO,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_RUSTBORO_CITY, .x = 20, .y = 40, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEAF_MAUVILLE] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_MAUVILLE,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_MAUVILLE_CITY, .x = 21, .y = 9, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEAF_LILYCOVE] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_LILYCOVE,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEAF_LILYCOVE_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RED_BIRCHS_LAB] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_BIRCHS_LAB,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, .x = 9, .y = 6, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RED_ROUTE102] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_ROUTE102,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_ROUTE102, .x = 20, .y = 12, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RED_RUSTBORO] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_RUSTBORO,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_RUSTBORO_CITY, .x = 20, .y = 40, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RED_MAUVILLE] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_MAUVILLE,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_MAUVILLE_CITY, .x = 21, .y = 9, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RED_LILYCOVE] = {
        .kind = PHASE_E_KIND_CAMEO, .area = PHASE_E_AREA_LILYCOVE,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RED_LILYCOVE_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_MALE_TURTWIG_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_MALE_CHIMCHAR_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = MALE, .starter = 1, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_MALE_PIPLUP_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = MALE, .starter = 2, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_FEMALE_TURTWIG_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = FEMALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_FEMALE_CHIMCHAR_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = FEMALE, .starter = 1, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_FEMALE_PIPLUP_BATTLE] = {
        .kind = PHASE_E_KIND_THIRD_BATTLE, .area = PHASE_E_AREA_LILYCOVE,
        .gender = FEMALE, .starter = 2, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 17, .y = 35, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RIVAL_ROUTE103] = {
        .kind = PHASE_E_KIND_RIVAL, .area = PHASE_E_AREA_ROUTE103,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_ROUTE103, .x = 10, .y = 4, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RIVAL_RUSTBORO] = {
        .kind = PHASE_E_KIND_RIVAL, .area = PHASE_E_AREA_RUSTBORO,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_RUSTBORO_CITY, .x = 16, .y = 54, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RIVAL_ROUTE110] = {
        .kind = PHASE_E_KIND_RIVAL, .area = PHASE_E_AREA_ROUTE110,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_ROUTE110, .x = 34, .y = 57, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_RIVAL_ROUTE119] = {
        .kind = PHASE_E_KIND_RIVAL, .area = PHASE_E_AREA_ROUTE119,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_ROUTE119, .x = 25, .y = 30, .facing = DIR_SOUTH,
    },
    [PHASE_E_TEST_RIVAL_LILYCOVE] = {
        .kind = PHASE_E_KIND_RIVAL, .area = PHASE_E_AREA_LILYCOVE,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LILYCOVE_CITY, .x = 27, .y = 8, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_MOTHER_NEW_SYSTEM] = {
        .kind = PHASE_E_KIND_MOTHER, .area = PHASE_E_AREA_MAYS_HOUSE,
        .gender = MALE, .starter = 0, .newSystem = TRUE,
        .map = MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F, .x = 2, .y = 8, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEGACY_MALE] = {
        .kind = PHASE_E_KIND_LEGACY, .area = PHASE_E_AREA_MAYS_HOUSE,
        .gender = MALE, .starter = 0, .newSystem = FALSE,
        .map = MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F, .x = 2, .y = 8, .facing = DIR_NORTH,
    },
    [PHASE_E_TEST_LEGACY_FEMALE] = {
        .kind = PHASE_E_KIND_LEGACY, .area = PHASE_E_AREA_BRENDANS_HOUSE,
        .gender = FEMALE, .starter = 0, .newSystem = FALSE,
        .map = MAP_LITTLEROOT_TOWN_BRENDANS_HOUSE_1F, .x = 8, .y = 8, .facing = DIR_NORTH,
    },
};

static const u8 sErrorUnknownTest[] = _("Phase E setup failed:\nunknown test ID.");
static const u8 sErrorInvalidConfig[] = _("Phase E setup failed:\ninvalid test configuration.");
static const u8 sErrorParty[] = _("Phase E setup failed:\ncould not prepare the player party.");
static const u8 sErrorNewSystem[] = _("Phase E setup failed:\nnew-system state did not apply.");
static const u8 sErrorLegacy[] = _("Phase E setup failed:\nlegacy state did not apply.");
static const u8 sErrorBattle[] = _("Phase E setup failed:\nbattle state did not reset.");
static const u8 sErrorRival[] = _("Phase E setup failed:\nrival encounter state did not apply.");
static const u8 sErrorMother[] = _("Phase E setup failed:\nmother scene state did not apply.");

static void SetPhaseEError(const u8 *message)
{
    StringCopy(gStringVar1, message);
}

static void ClearTrainerFlags(const u16 *trainerIds, u32 count)
{
    u32 i;

    for (i = 0; i < count; i++)
        ClearTrainerFlag(trainerIds[i]);
}

static bool32 ApplyNewSystemBase(const struct PhaseETestConfig *config)
{
    gSaveBlock2Ptr->playerGender = config->gender;
    VarSet(VAR_STARTER_MON, config->starter);
    FlagSet(FLAG_SYSTEM_NEW_SINNOH);
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagClear(FLAG_HIDE_THIRD_TRAINER_CAMEO);
    return TRUE;
}

static bool32 ApplyLegacyBase(const struct PhaseETestConfig *config)
{
    gSaveBlock2Ptr->playerGender = config->gender;
    VarSet(VAR_STARTER_MON, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    FlagSet(FLAG_SYS_POKEMON_GET);
    FlagSet(FLAG_HIDE_THIRD_TRAINER_CAMEO);
    FlagSet(FLAG_HIDE_THIRD_TRAINER_BATTLE);

    // Let the player leave the house and reach the lab, Oldale and Route 103
    // without triggering unrelated early-game scenes.
    FlagSet(FLAG_RESCUED_BIRCH);
    VarSet(VAR_ROUTE101_STATE, 3);
    VarSet(VAR_BIRCH_LAB_STATE, 3);
    VarSet(VAR_LITTLEROOT_TOWN_STATE, 4);
    VarSet(VAR_LITTLEROOT_INTRO_STATE, 7);
    VarSet(VAR_LITTLEROOT_RIVAL_STATE, 4);
    VarSet(VAR_OLDALE_RIVAL_STATE, 0);
    FlagSet(FLAG_HIDE_OLDALE_TOWN_RIVAL);
    FlagClear(FLAG_MET_RIVAL_MOM);
    FlagClear(FLAG_HIDE_ROUTE_103_RIVAL);
    FlagClear(FLAG_DEFEATED_RIVAL_ROUTE103);
    ClearTrainerFlags(sRivalRoute103Ids, ARRAY_COUNT(sRivalRoute103Ids));

    if (config->gender == MALE)
    {
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 1);
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_MAY, 2);
        FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM);
    }
    else
    {
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_MAY, 1);
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 2);
        FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM);
    }
    return TRUE;
}

static bool32 ApplyCameoState(const struct PhaseETestConfig *config)
{
    if (config->area == PHASE_E_AREA_BIRCHS_LAB)
        VarSet(VAR_BIRCH_LAB_STATE, 3);
    else if (config->area == PHASE_E_AREA_RUSTBORO)
        VarSet(VAR_RUSTBORO_CITY_STATE, 8);
    return TRUE;
}

static bool32 ApplyThirdTrainerBattleState(void)
{
    FlagClear(FLAG_HIDE_THIRD_TRAINER_BATTLE);
    ClearTrainerFlags(sThirdTrainerIds, ARRAY_COUNT(sThirdTrainerIds));
    return TRUE;
}

static bool32 ApplyRivalState(const struct PhaseETestConfig *config)
{
    switch (config->area)
    {
    case PHASE_E_AREA_ROUTE103:
        FlagClear(FLAG_HIDE_ROUTE_103_RIVAL);
        FlagClear(FLAG_DEFEATED_RIVAL_ROUTE103);
        VarSet(VAR_OLDALE_RIVAL_STATE, 0);
        FlagSet(FLAG_HIDE_OLDALE_TOWN_RIVAL);
        ClearTrainerFlags(sRivalRoute103Ids, ARRAY_COUNT(sRivalRoute103Ids));
        break;
    case PHASE_E_AREA_RUSTBORO:
        VarSet(VAR_RUSTBORO_CITY_STATE, 7);
        FlagClear(FLAG_HIDE_RUSTBORO_CITY_RIVAL);
        FlagClear(FLAG_MET_RIVAL_RUSTBORO);
        FlagClear(FLAG_DEFEATED_RIVAL_RUSTBORO);
        ClearTrainerFlags(sRivalRustboroIds, ARRAY_COUNT(sRivalRustboroIds));
        break;
    case PHASE_E_AREA_ROUTE110:
        VarSet(VAR_ROUTE110_STATE, 0);
        VarSet(VAR_CYCLING_CHALLENGE_STATE, 0);
        FlagClear(FLAG_HIDE_ROUTE_110_RIVAL);
        FlagSet(FLAG_HIDE_ROUTE_110_RIVAL_ON_BIKE);
        ClearTrainerFlags(sRivalRoute110Ids, ARRAY_COUNT(sRivalRoute110Ids));
        break;
    case PHASE_E_AREA_ROUTE119:
        VarSet(VAR_ROUTE119_STATE, 0);
        FlagSet(FLAG_HIDE_ROUTE_119_RIVAL);
        FlagSet(FLAG_HIDE_ROUTE_119_RIVAL_ON_BIKE);
        ClearTrainerFlags(sRivalRoute119Ids, ARRAY_COUNT(sRivalRoute119Ids));
        break;
    case PHASE_E_AREA_LILYCOVE:
        FlagClear(FLAG_HIDE_LILYCOVE_CITY_RIVAL);
        FlagClear(FLAG_MET_RIVAL_LILYCOVE);
        FlagClear(FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE);
        ClearTrainerFlags(sRivalLilycoveIds, ARRAY_COUNT(sRivalLilycoveIds));
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

static bool32 ApplyMotherState(const struct PhaseETestConfig *config)
{
    VarSet(VAR_LITTLEROOT_INTRO_STATE, 7);
    FlagClear(FLAG_MET_RIVAL_MOM);
    if (config->gender == MALE)
    {
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 1);
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_MAY, 2);
        FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM);
    }
    else
    {
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_MAY, 1);
        VarSet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 2);
        FlagClear(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM);
        FlagSet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM);
    }
    return TRUE;
}

static bool32 GiveStarterPartyIfEmpty(const struct PhaseETestConfig *config)
{
    u32 i;

    if (CalculatePlayerPartyCount() != 0)
        return TRUE;

    for (i = 0; i < 3; i++)
    {
        u16 species = config->newSystem
            ? sNewStarterParty[config->starter][i]
            : sLegacyStarterParty[i];

        if (ScriptGiveMon(species, PHASE_E_TEST_PARTY_LEVEL, ITEM_NONE) != MON_GIVEN_TO_PARTY)
            return FALSE;
    }
    return CalculatePlayerPartyCount() >= 3;
}

static bool32 ValidateTrainerFlagsCleared(const u16 *trainerIds, u32 count)
{
    u32 i;

    for (i = 0; i < count; i++)
    {
        if (HasTrainerBeenFought(trainerIds[i]))
            return FALSE;
    }
    return TRUE;
}

static bool32 ValidateState(const struct PhaseETestConfig *config)
{
    if (gSaveBlock2Ptr->playerGender != config->gender
     || VarGet(VAR_STARTER_MON) != config->starter
     || CalculatePlayerPartyCount() == 0)
        return FALSE;

    if (config->newSystem)
    {
        if (!FlagGet(FLAG_SYSTEM_NEW_SINNOH)
         || StarterOwnership_GetSystem() != STARTER_SYSTEM_NEW_SINNOH
         || FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO))
        {
            SetPhaseEError(sErrorNewSystem);
            return FALSE;
        }
    }
    else
    {
        if (FlagGet(FLAG_SYSTEM_NEW_SINNOH)
         || StarterOwnership_GetSystem() != STARTER_SYSTEM_LEGACY_HOENN
         || !FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO)
         || !FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE))
        {
            SetPhaseEError(sErrorLegacy);
            return FALSE;
        }
    }

    switch (config->kind)
    {
    case PHASE_E_KIND_CAMEO:
        if (config->area == PHASE_E_AREA_BIRCHS_LAB && VarGet(VAR_BIRCH_LAB_STATE) != 3)
            return FALSE;
        if (config->area == PHASE_E_AREA_RUSTBORO && VarGet(VAR_RUSTBORO_CITY_STATE) != 8)
            return FALSE;
        break;
    case PHASE_E_KIND_THIRD_BATTLE:
        if (FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE)
         || !ValidateTrainerFlagsCleared(sThirdTrainerIds, ARRAY_COUNT(sThirdTrainerIds)))
        {
            SetPhaseEError(sErrorBattle);
            return FALSE;
        }
        break;
    case PHASE_E_KIND_RIVAL:
        switch (config->area)
        {
        case PHASE_E_AREA_ROUTE103:
            if (FlagGet(FLAG_HIDE_ROUTE_103_RIVAL)
             || FlagGet(FLAG_DEFEATED_RIVAL_ROUTE103)
             || !ValidateTrainerFlagsCleared(sRivalRoute103Ids, ARRAY_COUNT(sRivalRoute103Ids)))
                goto RivalFailed;
            break;
        case PHASE_E_AREA_RUSTBORO:
            if (VarGet(VAR_RUSTBORO_CITY_STATE) != 7
             || FlagGet(FLAG_HIDE_RUSTBORO_CITY_RIVAL)
             || FlagGet(FLAG_MET_RIVAL_RUSTBORO)
             || FlagGet(FLAG_DEFEATED_RIVAL_RUSTBORO)
             || !ValidateTrainerFlagsCleared(sRivalRustboroIds, ARRAY_COUNT(sRivalRustboroIds)))
                goto RivalFailed;
            break;
        case PHASE_E_AREA_ROUTE110:
            if (VarGet(VAR_ROUTE110_STATE) != 0
             || FlagGet(FLAG_HIDE_ROUTE_110_RIVAL)
             || !FlagGet(FLAG_HIDE_ROUTE_110_RIVAL_ON_BIKE)
             || !ValidateTrainerFlagsCleared(sRivalRoute110Ids, ARRAY_COUNT(sRivalRoute110Ids)))
                goto RivalFailed;
            break;
        case PHASE_E_AREA_ROUTE119:
            if (VarGet(VAR_ROUTE119_STATE) != 0
             || !FlagGet(FLAG_HIDE_ROUTE_119_RIVAL)
             || !FlagGet(FLAG_HIDE_ROUTE_119_RIVAL_ON_BIKE)
             || !ValidateTrainerFlagsCleared(sRivalRoute119Ids, ARRAY_COUNT(sRivalRoute119Ids)))
                goto RivalFailed;
            break;
        case PHASE_E_AREA_LILYCOVE:
            if (FlagGet(FLAG_HIDE_LILYCOVE_CITY_RIVAL)
             || FlagGet(FLAG_MET_RIVAL_LILYCOVE)
             || FlagGet(FLAG_DECLINED_RIVAL_BATTLE_LILYCOVE)
             || !ValidateTrainerFlagsCleared(sRivalLilycoveIds, ARRAY_COUNT(sRivalLilycoveIds)))
                goto RivalFailed;
            break;
        default:
            goto RivalFailed;
        }
        break;
    case PHASE_E_KIND_MOTHER:
        if (VarGet(VAR_LITTLEROOT_INTRO_STATE) != 7
         || FlagGet(FLAG_MET_RIVAL_MOM))
            goto MotherFailed;
        if (config->gender == MALE)
        {
            if (VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN) != 1
             || VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY) != 2
             || FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM)
             || !FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MOM))
                goto MotherFailed;
        }
        else
        {
            if (VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY) != 1
             || VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN) != 2
             || FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM)
             || !FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_MOM))
                goto MotherFailed;
        }
        break;
    case PHASE_E_KIND_LEGACY:
        if (FlagGet(FLAG_HIDE_ROUTE_103_RIVAL)
         || FlagGet(FLAG_DEFEATED_RIVAL_ROUTE103)
         || !ValidateTrainerFlagsCleared(sRivalRoute103Ids, ARRAY_COUNT(sRivalRoute103Ids)))
            goto RivalFailed;
        if (config->gender == MALE)
        {
            if (VarGet(VAR_LITTLEROOT_HOUSES_STATE_BRENDAN) != 1
             || FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_MOM))
            {
                SetPhaseEError(sErrorMother);
                return FALSE;
            }
        }
        else
        {
            if (VarGet(VAR_LITTLEROOT_HOUSES_STATE_MAY) != 1
             || FlagGet(FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_MOM))
            {
                SetPhaseEError(sErrorMother);
                return FALSE;
            }
        }
        break;
    default:
        SetPhaseEError(sErrorInvalidConfig);
        return FALSE;
    }

    return TRUE;

RivalFailed:
    SetPhaseEError(sErrorRival);
    return FALSE;

MotherFailed:
    SetPhaseEError(sErrorMother);
    return FALSE;
}

static bool8 FieldCallback_PhaseEFaceDir(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    u32 testId = VarGet(VAR_0x8004);

    if (testId < PHASE_E_TEST_COUNT)
        ObjectEventTurn(player, sPhaseETests[testId].facing);
    if (gFieldCallback != NULL)
        gFieldCallback();
    else
        FieldCB_DefaultWarpExit();
    return TRUE;
}

u32 PhaseETestSuite_GetCount(void)
{
    return PHASE_E_TEST_COUNT;
}

const struct PhaseETestConfig *PhaseETestSuite_GetConfig(u32 testId)
{
    if (testId >= PHASE_E_TEST_COUNT)
        return NULL;
    return &sPhaseETests[testId];
}

const u8 *PhaseETestSuite_GetLastError(void)
{
    return gStringVar1;
}

bool32 PhaseETestSuite_Apply(u32 testId)
{
    const struct PhaseETestConfig *config;
    bool32 ok = TRUE;

    gStringVar1[0] = EOS;

    if (testId >= PHASE_E_TEST_COUNT)
    {
        SetPhaseEError(sErrorUnknownTest);
        return FALSE;
    }
    config = &sPhaseETests[testId];
    if (config->starter >= 3 || config->gender > FEMALE || config->map == MAP_UNDEFINED)
    {
        SetPhaseEError(sErrorInvalidConfig);
        return FALSE;
    }

    if (config->newSystem)
        ApplyNewSystemBase(config);
    else
        ApplyLegacyBase(config);

    switch (config->kind)
    {
    case PHASE_E_KIND_CAMEO:
        ok = ApplyCameoState(config);
        break;
    case PHASE_E_KIND_THIRD_BATTLE:
        ok = ApplyThirdTrainerBattleState();
        break;
    case PHASE_E_KIND_RIVAL:
        ok = ApplyRivalState(config);
        break;
    case PHASE_E_KIND_MOTHER:
        ok = ApplyMotherState(config);
        break;
    case PHASE_E_KIND_LEGACY:
        ok = TRUE;
        break;
    default:
        SetPhaseEError(sErrorInvalidConfig);
        return FALSE;
    }
    if (!ok)
    {
        SetPhaseEError(sErrorInvalidConfig);
        return FALSE;
    }

    if (!GiveStarterPartyIfEmpty(config))
    {
        SetPhaseEError(sErrorParty);
        return FALSE;
    }
    HealPlayerParty();
    CalculatePlayerPartyCount();

    if (!ValidateState(config))
    {
        if (gStringVar1[0] == EOS)
            SetPhaseEError(sErrorInvalidConfig);
        return FALSE;
    }

    return TRUE;
}

void PhaseETestSuite_ApplyFromScript(struct ScriptContext *ctx)
{
    u32 testId = VarGet(VAR_0x8004);
    bool32 ok = PhaseETestSuite_Apply(testId);

    (void)ctx;
    VarSet(VAR_RESULT, ok ? TRUE : FALSE);
    if (ok)
        gFieldCallback2 = FieldCallback_PhaseEFaceDir;
}

#else

typedef int PhaseETestSuiteFrlgPlaceholder;

#endif // !IS_FRLG
