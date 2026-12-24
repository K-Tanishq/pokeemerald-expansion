#include <string.h>

#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "character_identity.h"
#include "data.h"
#include "difficulty.h"
#include "event_data.h"
#include "field_specials.h"
#include "global.fieldmap.h"
#include "load_save.h"
#include "pokemon.h"
#include "starter_ownership.h"
#include "string_util.h"
#include "test/test.h"
#include "third_trainer.h"
#include "constants/characters.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/species.h"
#include "constants/trainer_types.h"
#include "constants/trainers.h"
#include "constants/vars.h"

extern void GetRivalSonDaughterString(void);

extern const struct MapEvents LittlerootTown_ProfessorBirchsLab_MapEvents;
extern const struct MapEvents LittlerootTown_MaysHouse_1F_MapEvents;
extern const struct MapEvents LittlerootTown_MaysHouse_2F_MapEvents;
extern const struct MapEvents LittlerootTown_BrendansHouse_1F_MapEvents;
extern const struct MapEvents LittlerootTown_BrendansHouse_2F_MapEvents;
extern const struct MapEvents Route102_MapEvents;
extern const struct MapEvents RustboroCity_MapEvents;
extern const struct MapEvents MauvilleCity_MapEvents;
extern const struct MapEvents LilycoveCity_MapEvents;

extern const u8 LittlerootTown_ProfessorBirchsLab_EventScript_ThirdTrainer[];
extern const u8 Route102_EventScript_ThirdTrainer[];
extern const u8 RustboroCity_EventScript_ThirdTrainer[];
extern const u8 MauvilleCity_EventScript_ThirdTrainer[];
extern const u8 LilycoveCity_EventScript_ThirdTrainer[];
extern const u8 RivalsHouse_1F_Text_AnotherSonBlue[];
extern const u8 OldaleTown_Text_BlueIntroduction[];

static const u8 sSonText[] = _("son");
static const u8 sDaughterText[] = _("daughter");
static const u8 sLeafName[] = _("LEAF");
static const u8 sRedName[] = _("RED");

static const enum Gender sPlayerGenders[2] = { MALE, FEMALE };

static const enum Species sCounterStarters[3] = {
    SPECIES_PIPLUP,
    SPECIES_TURTWIG,
    SPECIES_CHIMCHAR,
};

static const enum Species sMiddleStages[3] = {
    SPECIES_PRINPLUP,
    SPECIES_GROTLE,
    SPECIES_MONFERNO,
};

static const u16 sBattleTrainerIds[2][3] = {
    {
        TRAINER_THIRD_TRAINER_MALE_TURTWIG,
        TRAINER_THIRD_TRAINER_MALE_CHIMCHAR,
        TRAINER_THIRD_TRAINER_MALE_PIPLUP,
    },
    {
        TRAINER_THIRD_TRAINER_FEMALE_TURTWIG,
        TRAINER_THIRD_TRAINER_FEMALE_CHIMCHAR,
        TRAINER_THIRD_TRAINER_FEMALE_PIPLUP,
    },
};

static void ClearThirdTrainerHideFlags(void)
{
    FlagClear(FLAG_HIDE_THIRD_TRAINER_CAMEO);
    FlagClear(FLAG_HIDE_THIRD_TRAINER_BATTLE);
}

static void ResetThirdTrainerState(enum Gender gender, u16 starterMon)
{
    InitEventData();
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
    gBattleTypeFlags = 0;
    ZeroPlayerPartyMons();
    gSaveBlock1Ptr->playerPartyCount = 0;
    gSaveBlock2Ptr->playerGender = gender;
    VarSet(VAR_STARTER_MON, starterMon);
    StarterOwnership_SetNewSystemMarker();
    ClearThirdTrainerHideFlags();
    for (u16 i = 0; i < 6; i++)
        ClearTrainerFlag(TRAINER_THIRD_TRAINER_MALE_TURTWIG + i);
}

static void ExpectGeneratedParty(const enum Species *species, const u8 *levels, u8 count)
{
    for (u8 i = 0; i < count; i++)
    {
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][i], MON_DATA_SPECIES), species[i]);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][i], MON_DATA_LEVEL), levels[i]);
    }
}

static u32 CountObjectsAt(const struct MapEvents *events, s16 x, s16 y)
{
    u32 count = 0;

    for (u32 i = 0; i < events->objectEventCount; i++)
    {
        if (events->objectEvents[i].x == x && events->objectEvents[i].y == y)
            count++;
    }
    return count;
}

static const struct ObjectEventTemplate *FindThirdTrainerObject(const struct MapEvents *events,
                                                                 s16 x, s16 y, const u8 *script)
{
    for (u32 i = 0; i < events->objectEventCount; i++)
    {
        const struct ObjectEventTemplate *object = &events->objectEvents[i];

        if (object->script == script)
        {
            EXPECT_EQ(object->x, x);
            EXPECT_EQ(object->y, y);
            return object;
        }
    }
    return NULL;
}

static void ExpectNoBlockingEventAt(const struct MapEvents *events, s16 x, s16 y)
{
    for (u32 i = 0; i < events->warpCount; i++)
        EXPECT(!(events->warps[i].x == x && events->warps[i].y == y));
    for (u32 i = 0; i < events->coordEventCount; i++)
        EXPECT(!(events->coordEvents[i].x == x && events->coordEvents[i].y == y));
    for (u32 i = 0; i < events->bgEventCount; i++)
        EXPECT(!((s16)events->bgEvents[i].x == x && (s16)events->bgEvents[i].y == y));
}

TEST("Third trainer: all six identity and starter combinations")
{
    for (u16 g = 0; g < ARRAY_COUNT(sPlayerGenders); g++)
    {
        for (u16 starter = 0; starter < 3; starter++)
        {
            enum Gender gender = sPlayerGenders[g];
            enum CharacterIdentity expectedIdentity = (gender == MALE) ? CHARACTER_LEAF : CHARACTER_RED;
            enum TrainerPicID expectedPic = (gender == MALE) ? TRAINER_PIC_LEAF : TRAINER_PIC_RED;
            const u8 *expectedName = (gender == MALE) ? sLeafName : sRedName;
            u32 expectedTrainerGender = (gender == MALE) ? TRAINER_GENDER_FEMALE : TRAINER_GENDER_MALE;
            u16 expectedId = sBattleTrainerIds[g][starter];
            enum Species expectedParty[3] = { SPECIES_SWELLOW, SPECIES_LINOONE, sMiddleStages[starter] };
            static const u8 sExpectedLevels[3] = { 30, 30, 32 };

            ResetThirdTrainerState(gender, starter);

            EXPECT_EQ(CharacterIdentity_GetThirdTrainer(gender), expectedIdentity);
            EXPECT_EQ(ThirdTrainer_GetOverworldGfxId(), CharacterIdentity_GetNormalOverworldGfxId(expectedIdentity));
            EXPECT_EQ(ThirdTrainer_GetCounterStarterSpecies(), sCounterStarters[starter]);
            EXPECT_EQ(ThirdTrainer_GetBattleTrainerId(), expectedId);
            EXPECT_EQ(gSpecialVar_Result, expectedId);

            const struct Trainer *trainer = GetTrainerStructFromId(expectedId);
            EXPECT(trainer != NULL);
            EXPECT_EQ(trainer->trainerPic, expectedPic);
            EXPECT_EQ((u32)trainer->gender, expectedTrainerGender);
            EXPECT(StringCompare(trainer->trainerName, expectedName) == 0);
            EXPECT_EQ((u32)trainer->partySize, 3);
            for (u8 i = 0; i < 3; i++)
            {
                EXPECT_EQ(trainer->party[i].species, expectedParty[i]);
                EXPECT_EQ(trainer->party[i].lvl, sExpectedLevels[i]);
            }

            CreateNPCTrainerPartyFromTrainer(&gParties[B_TRAINER_OPPONENT_A][0], trainer);
            ExpectGeneratedParty(expectedParty, sExpectedLevels, 3);
        }
    }
}

TEST("Third trainer: appearances follow the Sinnoh marker and player gender")
{
    ResetThirdTrainerState(MALE, 0);
    ThirdTrainer_SetupCameo();
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_1), OBJ_EVENT_GFX_LEAF);
    EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));

    ResetThirdTrainerState(FEMALE, 0);
    ThirdTrainer_SetupCameo();
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_1), OBJ_EVENT_GFX_RED);
    EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));

    ResetThirdTrainerState(MALE, 0);
    ThirdTrainer_SetupBattle();
    EXPECT(!FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));

    // After the optional battle, the defeat hide flag must survive later map loads.
    FlagSet(FLAG_HIDE_THIRD_TRAINER_BATTLE);
    ThirdTrainer_SetupBattle();
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));

    ResetThirdTrainerState(MALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    ClearThirdTrainerHideFlags();
    ThirdTrainer_SetupCameo();
    ThirdTrainer_SetupBattle();
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_1), OBJ_EVENT_GFX_LEAF);
    EXPECT_EQ(ThirdTrainer_GetCounterStarterSpecies(), SPECIES_NONE);
    EXPECT_EQ(ThirdTrainer_GetBattleTrainerId(), TRAINER_NONE);

    ResetThirdTrainerState(FEMALE, 2);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    ClearThirdTrainerHideFlags();
    ThirdTrainer_SetupCameo();
    ThirdTrainer_SetupBattle();
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_CAMEO));
    EXPECT(FlagGet(FLAG_HIDE_THIRD_TRAINER_BATTLE));
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_1), OBJ_EVENT_GFX_RED);
    EXPECT_EQ(ThirdTrainer_GetBattleTrainerId(), TRAINER_NONE);
}

TEST("Third trainer: four cameo objects use the planned maps and coordinates")
{
    static const struct {
        const struct MapEvents *events;
        const u8 *script;
        s16 x;
        s16 y;
    } sCameos[4] = {
        { &LittlerootTown_ProfessorBirchsLab_MapEvents, LittlerootTown_ProfessorBirchsLab_EventScript_ThirdTrainer, 9, 5 },
        { &Route102_MapEvents, Route102_EventScript_ThirdTrainer, 20, 11 },
        { &RustboroCity_MapEvents, RustboroCity_EventScript_ThirdTrainer, 20, 39 },
        { &MauvilleCity_MapEvents, MauvilleCity_EventScript_ThirdTrainer, 21, 8 },
    };

    for (u16 i = 0; i < ARRAY_COUNT(sCameos); i++)
    {
        const struct ObjectEventTemplate *object = FindThirdTrainerObject(sCameos[i].events,
                                                                          sCameos[i].x, sCameos[i].y,
                                                                          sCameos[i].script);
        EXPECT(object != NULL);
        if (object == NULL)
            continue;

        EXPECT_EQ(object->graphicsId, OBJ_EVENT_GFX_VAR_1);
        EXPECT_EQ(object->flagId, FLAG_HIDE_THIRD_TRAINER_CAMEO);
        EXPECT_EQ(object->trainerType, TRAINER_TYPE_NONE);
        EXPECT_EQ(object->elevation, 3);
        EXPECT_EQ(CountObjectsAt(sCameos[i].events, sCameos[i].x, sCameos[i].y), 1);
        ExpectNoBlockingEventAt(sCameos[i].events, sCameos[i].x, sCameos[i].y);
    }
}

TEST("Third trainer: Lilycove optional battle object and no repeat after defeat")
{
    const struct MapEvents *events = &LilycoveCity_MapEvents;
    const struct ObjectEventTemplate *object = FindThirdTrainerObject(events, 17, 34,
                                                                       LilycoveCity_EventScript_ThirdTrainer);
    EXPECT(object != NULL);
    if (object != NULL)
    {
        EXPECT_EQ(object->graphicsId, OBJ_EVENT_GFX_VAR_1);
        EXPECT_EQ(object->flagId, FLAG_HIDE_THIRD_TRAINER_BATTLE);
        EXPECT_EQ(object->trainerType, TRAINER_TYPE_NONE);
        EXPECT_EQ(object->elevation, 3);
    }
    EXPECT_EQ(CountObjectsAt(events, 17, 34), 1);
    ExpectNoBlockingEventAt(events, 17, 34);

    EXPECT_EQ(TRAINER_THIRD_TRAINER_MALE_TURTWIG, 855);
    EXPECT_EQ(TRAINER_THIRD_TRAINER_FEMALE_PIPLUP, 860);
    EXPECT_EQ(TRAINER_MAY_PLACEHOLDER, 854);
    EXPECT(TRAINERS_COUNT <= MAX_TRAINERS_COUNT);

    for (u16 i = 0; i < 6; i++)
    {
        u16 trainerId = TRAINER_THIRD_TRAINER_MALE_TURTWIG + i;

        EXPECT(TRAINER_FLAGS_START + trainerId <= TRAINER_FLAGS_END);
        ResetThirdTrainerState(FEMALE, 0);
        EXPECT(!HasTrainerBeenFought(trainerId));
        SetTrainerFlag(trainerId);
        EXPECT(HasTrainerBeenFought(trainerId));
        for (u16 j = 0; j < 6; j++)
        {
            u16 otherId = TRAINER_THIRD_TRAINER_MALE_TURTWIG + j;
            EXPECT_EQ(HasTrainerBeenFought(otherId), (otherId == trainerId));
        }
        ClearTrainerFlag(trainerId);
        EXPECT(!HasTrainerBeenFought(trainerId));
    }
}

TEST("Third trainer: rival mother describes Leaf or Red for both systems")
{
    ResetThirdTrainerState(MALE, 0);
    GetRivalSonDaughterString();
    EXPECT_EQ(StringCompare(gStringVar1, sDaughterText), 0);

    ResetThirdTrainerState(FEMALE, 0);
    GetRivalSonDaughterString();
    EXPECT_EQ(StringCompare(gStringVar1, sSonText), 0);

    // Legacy saves keep the original gender-dependent rival wording.
    ResetThirdTrainerState(MALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    GetRivalSonDaughterString();
    EXPECT_EQ(StringCompare(gStringVar1, sDaughterText), 0);

    ResetThirdTrainerState(FEMALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    GetRivalSonDaughterString();
    EXPECT_EQ(StringCompare(gStringVar1, sSonText), 0);
}

TEST("Third trainer: rival name placeholder selects Blue for new-system saves")
{
    static const u8 sBlueText[] = _("BLUE");
    static const u8 sMayText[] = _("MAY");
    static const u8 sBrendanText[] = _("BRENDAN");

    ResetThirdTrainerState(MALE, 0);
    EXPECT_EQ(StringCompare(GetExpandedPlaceholder(PLACEHOLDER_ID_RIVAL), sBlueText), 0);

    ResetThirdTrainerState(FEMALE, 0);
    EXPECT_EQ(StringCompare(GetExpandedPlaceholder(PLACEHOLDER_ID_RIVAL), sBlueText), 0);

    ResetThirdTrainerState(MALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StringCompare(GetExpandedPlaceholder(PLACEHOLDER_ID_RIVAL), sMayText), 0);

    ResetThirdTrainerState(FEMALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    EXPECT_EQ(StringCompare(GetExpandedPlaceholder(PLACEHOLDER_ID_RIVAL), sBrendanText), 0);
}

TEST("Third trainer: house child objects use dynamic graphics and never Blue")
{
    static const struct {
        const struct MapEvents *events;
        s16 x;
        s16 y;
        u16 flagId;
    } sHouseObjects[4] = {
        { &LittlerootTown_MaysHouse_1F_MapEvents, 2, 8, FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_MAY },
        { &LittlerootTown_BrendansHouse_1F_MapEvents, 8, 8, FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_BRENDAN },
        { &LittlerootTown_MaysHouse_2F_MapEvents, 1, 1, FLAG_HIDE_LITTLEROOT_TOWN_MAYS_HOUSE_RIVAL_BEDROOM },
        { &LittlerootTown_BrendansHouse_2F_MapEvents, 7, 1, FLAG_HIDE_LITTLEROOT_TOWN_BRENDANS_HOUSE_RIVAL_BEDROOM },
    };

    for (u16 i = 0; i < ARRAY_COUNT(sHouseObjects); i++)
    {
        bool32 found = FALSE;

        for (u16 j = 0; j < sHouseObjects[i].events->objectEventCount; j++)
        {
            const struct ObjectEventTemplate *object = &sHouseObjects[i].events->objectEvents[j];

            EXPECT_NE(object->graphicsId, OBJ_EVENT_GFX_BLUE);
            if (object->x == sHouseObjects[i].x && object->y == sHouseObjects[i].y
             && object->flagId == sHouseObjects[i].flagId)
            {
                EXPECT_EQ(object->graphicsId, OBJ_EVENT_GFX_VAR_F);
                found = TRUE;
            }
        }
        EXPECT(found);
    }
}

TEST("Third trainer: mother's added Blue line and Oldale introduction text")
{
    static const u8 sExpectedMotherLine[] = _(
        "I have another son about your age.\n"
        "He's quite different from his sibling—\l"
        "much more spirited and competitive!");
    static const u8 sExpectedBlueIntro[] = _(
        "{RIVAL}: Hey, {PLAYER}!\p"
        "I'm {RIVAL}. I'm the rival that\n"
        "PROF. BIRCH wants you to meet.\p"
        "My sibling is friendly, but I'm much\n"
        "more spirited and competitive.\p"
        "I'm tougher than my sibling, and I\n"
        "won't lose to you!\p"
        "Come to ROUTE 103. I'll show you what\n"
        "a real rival can do!");

    EXPECT_EQ(StringCompare(RivalsHouse_1F_Text_AnotherSonBlue, sExpectedMotherLine), 0);
    EXPECT_EQ(StringCompare(OldaleTown_Text_BlueIntroduction, sExpectedBlueIntro), 0);
}

TEST("Third trainer: house child graphics select Leaf or Red only on new-system saves")
{
    ResetThirdTrainerState(MALE, 0);
    EXPECT_EQ(ThirdTrainer_GetHouseChildGfxId(), OBJ_EVENT_GFX_LEAF);
    ThirdTrainer_SetupHouseChild();
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_F), OBJ_EVENT_GFX_LEAF);

    ResetThirdTrainerState(FEMALE, 0);
    EXPECT_EQ(ThirdTrainer_GetHouseChildGfxId(), OBJ_EVENT_GFX_RED);
    ThirdTrainer_SetupHouseChild();
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_F), OBJ_EVENT_GFX_RED);

    ResetThirdTrainerState(MALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    FlagSet(FLAG_SYS_POKEMON_GET);
    EXPECT_EQ(ThirdTrainer_GetHouseChildGfxId(), OBJ_EVENT_GFX_MAY_NORMAL);
    ThirdTrainer_SetupHouseChild();
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_F), OBJ_EVENT_GFX_MAY_NORMAL);

    ResetThirdTrainerState(FEMALE, 0);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    FlagSet(FLAG_SYS_POKEMON_GET);
    EXPECT_EQ(ThirdTrainer_GetHouseChildGfxId(), OBJ_EVENT_GFX_BRENDAN_NORMAL);
    ThirdTrainer_SetupHouseChild();
    EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_F), OBJ_EVENT_GFX_BRENDAN_NORMAL);
}

TEST("Third trainer: normal new-game house intro selects Leaf or Red before starter")
{
    for (u16 g = 0; g < ARRAY_COUNT(sPlayerGenders); g++)
    {
        enum Gender gender = sPlayerGenders[g];

        ResetThirdTrainerState(gender, 0);
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
        FlagClear(FLAG_SYS_POKEMON_GET);

        EXPECT(ThirdTrainer_IsHouseSceneNewSystem());
        ThirdTrainer_GetHouseSceneMode();
        EXPECT_EQ(gSpecialVar_Result, TRUE);
        EXPECT_EQ(ThirdTrainer_GetHouseChildGfxId(),
                  (gender == MALE) ? OBJ_EVENT_GFX_LEAF : OBJ_EVENT_GFX_RED);
        ThirdTrainer_SetupHouseChild();
        EXPECT_EQ(VarGet(VAR_OBJ_GFX_ID_F),
                  (gender == MALE) ? OBJ_EVENT_GFX_LEAF : OBJ_EVENT_GFX_RED);

        FlagSet(FLAG_SYS_POKEMON_GET);
        EXPECT(!ThirdTrainer_IsHouseSceneNewSystem());
        ThirdTrainer_GetHouseSceneMode();
        EXPECT_EQ(gSpecialVar_Result, FALSE);
        EXPECT_EQ(ThirdTrainer_GetHouseChildGfxId(),
                  (gender == MALE) ? OBJ_EVENT_GFX_MAY_NORMAL : OBJ_EVENT_GFX_BRENDAN_NORMAL);
    }
}
