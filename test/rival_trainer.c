#include "global.h"
#include "battle.h"
#include "battle_partner.h"
#include "battle_setup.h"
#include "data.h"
#include "event_data.h"
#include "load_save.h"
#include "main.h"
#include "pokemon.h"
#include "rival_trainer.h"
#include "starter_ownership.h"
#include "string_util.h"
#include "test/test.h"
#include "constants/battle_ai.h"
#include "constants/battle_partner.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/species.h"
#include "constants/trainers.h"
#include "constants/vars.h"

static const u8 sBrendanName[] = _("BRENDAN");
static const u8 sBlueName[] = _("BLUE");
static const u8 sRivalName[] = _("RIVAL");

static const enum Species sPlayerStarterSpecies[3] = {
    SPECIES_TURTWIG,
    SPECIES_CHIMCHAR,
    SPECIES_PIPLUP,
};

static const enum Species sBlueStarterSpecies[3] = {
    SPECIES_CHIMCHAR,
    SPECIES_PIPLUP,
    SPECIES_TURTWIG,
};

static const enum Species sBlueMiddleSpecies[3] = {
    SPECIES_MONFERNO,
    SPECIES_PRINPLUP,
    SPECIES_GROTLE,
};

static const enum Species sLegacyRoute103Species[3] = {
    SPECIES_TORCHIC,
    SPECIES_MUDKIP,
    SPECIES_TREECKO,
};

static const u16 sBlueTrainerIds[5][3] = {
    {
        TRAINER_BRENDAN_ROUTE_103_TREECKO,
        TRAINER_BRENDAN_ROUTE_103_TORCHIC,
        TRAINER_BRENDAN_ROUTE_103_MUDKIP,
    },
    {
        TRAINER_BRENDAN_RUSTBORO_TREECKO,
        TRAINER_BRENDAN_RUSTBORO_TORCHIC,
        TRAINER_BRENDAN_RUSTBORO_MUDKIP,
    },
    {
        TRAINER_BRENDAN_ROUTE_110_TREECKO,
        TRAINER_BRENDAN_ROUTE_110_TORCHIC,
        TRAINER_BRENDAN_ROUTE_110_MUDKIP,
    },
    {
        TRAINER_BRENDAN_ROUTE_119_TREECKO,
        TRAINER_BRENDAN_ROUTE_119_TORCHIC,
        TRAINER_BRENDAN_ROUTE_119_MUDKIP,
    },
    {
        TRAINER_BRENDAN_LILYCOVE_TREECKO,
        TRAINER_BRENDAN_LILYCOVE_TORCHIC,
        TRAINER_BRENDAN_LILYCOVE_MUDKIP,
    },
};

static const u16 sMayGroupIds[5] = {
    TRAINER_MAY_ROUTE_103_TREECKO,
    TRAINER_MAY_RUSTBORO_TREECKO,
    TRAINER_MAY_ROUTE_110_TREECKO,
    TRAINER_MAY_ROUTE_119_TREECKO,
    TRAINER_MAY_LILYCOVE_TREECKO,
};

static const u16 sMayAllIds[15] = {
    TRAINER_MAY_ROUTE_103_TREECKO,
    TRAINER_MAY_ROUTE_103_TORCHIC,
    TRAINER_MAY_ROUTE_103_MUDKIP,
    TRAINER_MAY_RUSTBORO_TREECKO,
    TRAINER_MAY_RUSTBORO_TORCHIC,
    TRAINER_MAY_RUSTBORO_MUDKIP,
    TRAINER_MAY_ROUTE_110_TREECKO,
    TRAINER_MAY_ROUTE_110_TORCHIC,
    TRAINER_MAY_ROUTE_110_MUDKIP,
    TRAINER_MAY_ROUTE_119_TREECKO,
    TRAINER_MAY_ROUTE_119_TORCHIC,
    TRAINER_MAY_ROUTE_119_MUDKIP,
    TRAINER_MAY_LILYCOVE_TREECKO,
    TRAINER_MAY_LILYCOVE_TORCHIC,
    TRAINER_MAY_LILYCOVE_MUDKIP,
};

static const u8 sGroupPartyCount[5] = { 1, 2, 3, 3, 4 };

static const enum Species sGroupExpectedSpecies[5][3][4] = {
    {
        { SPECIES_CHIMCHAR },
        { SPECIES_PIPLUP },
        { SPECIES_TURTWIG },
    },
    {
        { SPECIES_LOTAD, SPECIES_CHIMCHAR },
        { SPECIES_SLUGMA, SPECIES_PIPLUP },
        { SPECIES_WINGULL, SPECIES_TURTWIG },
    },
    {
        { SPECIES_WINGULL, SPECIES_LOMBRE, SPECIES_MONFERNO },
        { SPECIES_LOMBRE, SPECIES_SLUGMA, SPECIES_PRINPLUP },
        { SPECIES_SLUGMA, SPECIES_WINGULL, SPECIES_GROTLE },
    },
    {
        { SPECIES_PELIPPER, SPECIES_LOMBRE, SPECIES_MONFERNO },
        { SPECIES_LOMBRE, SPECIES_SLUGMA, SPECIES_PRINPLUP },
        { SPECIES_SLUGMA, SPECIES_PELIPPER, SPECIES_GROTLE },
    },
    {
        { SPECIES_TROPIUS, SPECIES_PELIPPER, SPECIES_LUDICOLO, SPECIES_MONFERNO },
        { SPECIES_TROPIUS, SPECIES_LUDICOLO, SPECIES_SLUGMA, SPECIES_PRINPLUP },
        { SPECIES_TROPIUS, SPECIES_SLUGMA, SPECIES_PELIPPER, SPECIES_GROTLE },
    },
};

static const u8 sGroupExpectedLevels[5][3][4] = {
    {
        { 5 },
        { 5 },
        { 5 },
    },
    {
        { 13, 15 },
        { 13, 15 },
        { 13, 15 },
    },
    {
        { 18, 18, 20 },
        { 18, 18, 20 },
        { 18, 18, 20 },
    },
    {
        { 29, 29, 31 },
        { 29, 29, 31 },
        { 29, 29, 31 },
    },
    {
        { 31, 32, 32, 34 },
        { 31, 32, 32, 34 },
        { 31, 32, 32, 34 },
    },
};

static const enum Species sLegacyGroupSpecies[5][4] = {
    { SPECIES_TORCHIC },
    { SPECIES_LOTAD, SPECIES_TORCHIC },
    { SPECIES_WINGULL, SPECIES_LOMBRE, SPECIES_COMBUSKEN },
    { SPECIES_PELIPPER, SPECIES_LOMBRE, SPECIES_COMBUSKEN },
    { SPECIES_TROPIUS, SPECIES_PELIPPER, SPECIES_LUDICOLO, SPECIES_COMBUSKEN },
};

static void ResetRivalTestState(void)
{
    InitEventData();
    SetCurrentDifficultyLevel(DIFFICULTY_NORMAL);
    gBattleTypeFlags = 0;
    ZeroPlayerPartyMons();
    gSaveBlock1Ptr->playerPartyCount = 0;
    gSaveBlock2Ptr->playerGender = MALE;
}

static void SetNewSystemSave(u16 starterMon)
{
    ResetRivalTestState();
    VarSet(VAR_STARTER_MON, starterMon);
    StarterOwnership_SetNewSystemMarker();
}

static void SetLegacySave(u16 starterMon)
{
    ResetRivalTestState();
    VarSet(VAR_STARTER_MON, starterMon);
    FlagClear(FLAG_SYSTEM_NEW_SINNOH);
}

static void GenerateTrainerParty(u16 trainerId)
{
    gBattleTypeFlags = 0;
    CreateNPCTrainerPartyFromTrainer(&gParties[B_TRAINER_OPPONENT_A][0], GetTrainerStructFromId(trainerId));
}

static void ExpectGeneratedParty(enum BattleTrainer battler, const enum Species *species, const u8 *levels, u8 count)
{
    for (u8 i = 0; i < count; i++)
    {
        EXPECT_EQ(GetMonData(&gParties[battler][i], MON_DATA_SPECIES), species[i]);
        EXPECT_EQ(GetMonData(&gParties[battler][i], MON_DATA_LEVEL), levels[i]);
    }
}

TEST("Rival trainer: Sinnoh starter selections map to Blue counter-starters")
{
    for (u16 starter = 0; starter < 3; starter++)
    {
        SetNewSystemSave(starter);

        EXPECT_EQ(StarterOwnership_GetOwnedStarterSpecies(), sPlayerStarterSpecies[starter]);

        const struct Trainer *route103 = GetTrainerStructFromId(sBlueTrainerIds[0][starter]);
        EXPECT(route103 != NULL);
        EXPECT(route103 == RivalTrainer_GetOverlay(sBlueTrainerIds[0][starter]));
        EXPECT_EQ((u32)route103->partySize, 1);
        EXPECT_EQ(route103->party[0].species, sBlueStarterSpecies[starter]);
        EXPECT_EQ(route103->party[0].lvl, 5);

        const struct Trainer *route110 = GetTrainerStructFromId(sBlueTrainerIds[2][starter]);
        EXPECT_EQ(route110->party[route110->partySize - 1].species, sBlueMiddleSpecies[starter]);
        EXPECT_EQ(route110->party[route110->partySize - 1].lvl, 20);
    }
}

TEST("Rival trainer: all five encounter groups use Blue Sinnoh parties for new-system saves")
{
    static const enum TrainerPicID sGroupPics[5] = {
        TRAINER_PIC_RIVAL_EARLY_FRLG,
        TRAINER_PIC_RIVAL_EARLY_FRLG,
        TRAINER_PIC_RIVAL_EARLY_FRLG,
        TRAINER_PIC_RIVAL_LATE_FRLG,
        TRAINER_PIC_RIVAL_LATE_FRLG,
    };

    for (u16 starter = 0; starter < 3; starter++)
    {
        SetNewSystemSave(starter);

        for (u16 group = 0; group < 5; group++)
        {
            u16 trainerId = sBlueTrainerIds[group][starter];
            const struct Trainer *overlay = RivalTrainer_GetOverlay(trainerId);
            const struct Trainer *trainer = GetTrainerStructFromId(trainerId);
            u8 count = sGroupPartyCount[group];

            EXPECT(overlay != NULL);
            EXPECT(trainer == overlay);
            EXPECT(trainer != &gTrainers[GetTrainerDifficultyLevel(trainerId)][trainerId]);
            EXPECT_EQ(trainer->trainerClass, TRAINER_CLASS_RIVAL);
            EXPECT_EQ((u32)trainer->gender, TRAINER_GENDER_MALE);
            EXPECT_EQ((u32)trainer->encounterMusic, TRAINER_ENCOUNTER_MUSIC_MALE);
            EXPECT_EQ(trainer->trainerPic, sGroupPics[group]);
            EXPECT(StringCompare(trainer->trainerName, sBlueName) != 0);
            EXPECT(StringCompare(trainer->trainerName, sBrendanName) == 0);
            EXPECT_EQ(GetTrainerEncounterMusicId(trainerId), TRAINER_ENCOUNTER_MUSIC_MALE);
            EXPECT_EQ((u32)trainer->partySize, count);

            for (u8 i = 0; i < count; i++)
            {
                EXPECT_EQ(trainer->party[i].species, sGroupExpectedSpecies[group][starter][i]);
                EXPECT_EQ(trainer->party[i].lvl, sGroupExpectedLevels[group][starter][i]);
            }

            GenerateTrainerParty(trainerId);
            ExpectGeneratedParty(B_TRAINER_OPPONENT_A, sGroupExpectedSpecies[group][starter],
                                 sGroupExpectedLevels[group][starter], count);
        }
    }
}

TEST("Rival trainer: overlay is gated to new-system male rival IDs")
{
    SetNewSystemSave(0);

    for (u16 group = 0; group < 5; group++)
    {
        for (u16 starter = 0; starter < 3; starter++)
            EXPECT(RivalTrainer_GetOverlay(sBlueTrainerIds[group][starter]) != NULL);
    }
    for (u16 i = 0; i < ARRAY_COUNT(sMayAllIds); i++)
    {
        EXPECT(RivalTrainer_GetOverlay(sMayAllIds[i]) == NULL);
        EXPECT(GetTrainerStructFromId(sMayAllIds[i]) == &gTrainers[GetTrainerDifficultyLevel(sMayAllIds[i])][sMayAllIds[i]]);
    }
    for (u16 i = 0; i < ARRAY_COUNT(sMayGroupIds); i++)
    {
        EXPECT_EQ((u32)GetTrainerStructFromId(sMayGroupIds[i])->gender, TRAINER_GENDER_FEMALE);
        EXPECT_EQ((u32)GetTrainerStructFromId(sMayGroupIds[i])->encounterMusic, TRAINER_ENCOUNTER_MUSIC_FEMALE);
    }
    EXPECT(RivalTrainer_GetOverlay(TRAINER_ROXANNE_2) == NULL);

    for (u16 starter = 0; starter < 3; starter++)
    {
        SetLegacySave(starter);

        for (u16 group = 0; group < 5; group++)
        {
            for (u16 slot = 0; slot < 3; slot++)
            {
                u16 trainerId = sBlueTrainerIds[group][slot];
                EXPECT(RivalTrainer_GetOverlay(trainerId) == NULL);
                EXPECT(GetTrainerStructFromId(trainerId) == &gTrainers[GetTrainerDifficultyLevel(trainerId)][trainerId]);
            }
        }
    }
}

TEST("Rival trainer: legacy saves keep Hoenn parties and starter mapping")
{
    for (u16 starter = 0; starter < 3; starter++)
    {
        SetLegacySave(starter);
        u16 trainerId = sBlueTrainerIds[0][starter];
        const struct Trainer *trainer = GetTrainerStructFromId(trainerId);

        EXPECT(RivalTrainer_GetOverlay(trainerId) == NULL);
        EXPECT(trainer == &gTrainers[GetTrainerDifficultyLevel(trainerId)][trainerId]);
        EXPECT_EQ((u32)trainer->partySize, 1);
        EXPECT_EQ(trainer->party[0].species, sLegacyRoute103Species[starter]);
        EXPECT_EQ(trainer->party[0].lvl, 5);

        GenerateTrainerParty(trainerId);
        ExpectGeneratedParty(B_TRAINER_OPPONENT_A, &sLegacyRoute103Species[starter], sGroupExpectedLevels[0][starter], 1);
    }

    for (u16 group = 0; group < 5; group++)
    {
        SetLegacySave(0);
        u16 maleId = sBlueTrainerIds[group][0];
        u16 femaleId = sMayGroupIds[group];
        const struct Trainer *male = GetTrainerStructFromId(maleId);
        const struct Trainer *female = GetTrainerStructFromId(femaleId);
        u8 count = sGroupPartyCount[group];

        EXPECT(RivalTrainer_GetOverlay(maleId) == NULL);
        EXPECT(RivalTrainer_GetOverlay(femaleId) == NULL);
        EXPECT_EQ(male->trainerPic, TRAINER_PIC_BRENDAN);
        EXPECT_EQ((u32)male->gender, TRAINER_GENDER_MALE);
        EXPECT_EQ(female->trainerPic, TRAINER_PIC_MAY);
        EXPECT_EQ((u32)female->gender, TRAINER_GENDER_FEMALE);
        EXPECT_EQ((u32)female->encounterMusic, TRAINER_ENCOUNTER_MUSIC_FEMALE);
        EXPECT_EQ((u32)male->partySize, count);
        EXPECT_EQ((u32)female->partySize, count);

        for (u8 i = 0; i < count; i++)
        {
            EXPECT_EQ(male->party[i].species, sLegacyGroupSpecies[group][i]);
            EXPECT_EQ(female->party[i].species, sLegacyGroupSpecies[group][i]);
            EXPECT_EQ(male->party[i].lvl, sGroupExpectedLevels[group][0][i]);
            EXPECT_EQ(female->party[i].lvl, sGroupExpectedLevels[group][0][i]);
        }

        GenerateTrainerParty(maleId);
        ExpectGeneratedParty(B_TRAINER_OPPONENT_A, sLegacyGroupSpecies[group], sGroupExpectedLevels[group][0], count);

        GenerateTrainerParty(femaleId);
        ExpectGeneratedParty(B_TRAINER_OPPONENT_A, sLegacyGroupSpecies[group], sGroupExpectedLevels[group][0], count);
    }
}

TEST("Rival trainer: PARTNER_RIVAL uses male Sinnoh configuration in new-system saves")
{
    for (u16 starter = 0; starter < 3; starter++)
    {
        SetNewSystemSave(starter);
        u16 partnerId = TRAINER_PARTNER(PARTNER_RIVAL);
        const struct Trainer *partner = GetTrainerStructFromId(partnerId);
        u8 partnerName[TRAINER_NAME_LENGTH + 1];

        EXPECT(RivalTrainer_GetOverlay(partnerId) != NULL);
        EXPECT(partner == RivalTrainer_GetOverlay(partnerId));
        EXPECT_EQ(partner->trainerClass, TRAINER_CLASS_RIVAL);
        EXPECT_EQ((u32)partner->gender, TRAINER_GENDER_MALE);
        EXPECT_EQ((u32)partner->encounterMusic, TRAINER_ENCOUNTER_MUSIC_MALE);
        EXPECT_EQ(partner->trainerPic, TRAINER_PIC_BRENDAN);
        EXPECT_EQ((u32)partner->partySize, 3);
        EXPECT_EQ(partner->party[0].species, SPECIES_TAILLOW);
        EXPECT_EQ(partner->party[0].lvl, 16);
        EXPECT_EQ(partner->party[1].species, sBlueStarterSpecies[starter]);
        EXPECT_EQ(partner->party[1].lvl, 16);
        EXPECT_EQ(partner->party[2].species, SPECIES_RALTS);
        EXPECT_EQ(partner->party[2].lvl, 15);
        EXPECT_EQ(GetPartnerClass(partnerId), TRAINER_CLASS_RIVAL);
        GetInGamePartnerName(partnerName, partnerId);
        EXPECT(StringCompare(partnerName, sRivalName) == 0);

        FillPartnerParty(partnerId);

        {
            static const enum Species sOrder[3] = { SPECIES_TAILLOW, SPECIES_CHIMCHAR, SPECIES_RALTS };
            static const u8 sLevels[3] = { 16, 16, 15 };

            for (u8 i = 0; i < 3; i++)
            {
                enum Species expectedSpecies = i == 1 ? sBlueStarterSpecies[starter] : sOrder[i];
                EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PARTNER][i], MON_DATA_SPECIES), expectedSpecies);
                EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PARTNER][i], MON_DATA_LEVEL), sLevels[i]);
                EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PARTNER][i], MON_DATA_OT_GENDER), MALE);
            }
        }
    }
}

TEST("Rival trainer: PARTNER_RIVAL retains legacy configuration when marker is clear")
{
    SetLegacySave(0);
    u16 partnerId = TRAINER_PARTNER(PARTNER_RIVAL);
    const struct Trainer *partner = GetTrainerStructFromId(partnerId);
    u8 partnerName[TRAINER_NAME_LENGTH + 1];

    EXPECT(RivalTrainer_GetOverlay(partnerId) == NULL);
    EXPECT(partner == &gBattlePartners[GetBattlePartnerDifficultyLevel(partnerId)][GetPartnerIdFromTrainerId(partnerId)]);
    EXPECT_EQ(partner->trainerClass, TRAINER_CLASS_RIVAL);
    EXPECT_EQ((u32)partner->gender, TRAINER_GENDER_FEMALE);
    EXPECT_EQ((u32)partner->encounterMusic, TRAINER_ENCOUNTER_MUSIC_FEMALE);
    EXPECT_EQ(partner->trainerPic, TRAINER_PIC_MAY);
    EXPECT_EQ((u32)partner->partySize, 3);
    EXPECT_EQ(partner->party[0].species, SPECIES_TAILLOW);
    EXPECT_EQ(partner->party[1].species, SPECIES_TREECKO);
    EXPECT_EQ(partner->party[2].species, SPECIES_RALTS);
    EXPECT_EQ(partner->party[0].lvl, 16);
    EXPECT_EQ(partner->party[1].lvl, 16);
    EXPECT_EQ(partner->party[2].lvl, 15);
    EXPECT_EQ(GetPartnerClass(partnerId), TRAINER_CLASS_RIVAL);
    GetInGamePartnerName(partnerName, partnerId);
    EXPECT(StringCompare(partnerName, sRivalName) == 0);

    FillPartnerParty(partnerId);

    {
        static const enum Species sSpecies[3] = { SPECIES_TAILLOW, SPECIES_TREECKO, SPECIES_RALTS };
        static const u8 sLevels[3] = { 16, 16, 15 };

        for (u8 i = 0; i < 3; i++)
        {
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PARTNER][i], MON_DATA_SPECIES), sSpecies[i]);
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PARTNER][i], MON_DATA_LEVEL), sLevels[i]);
            EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PARTNER][i], MON_DATA_OT_GENDER), FEMALE);
        }
    }
}

TEST("Rival trainer: other battle partners remain unchanged")
{
    u16 stevenId = TRAINER_PARTNER(PARTNER_STEVEN);
    const struct Trainer *steven;

    SetLegacySave(0);
    steven = GetTrainerStructFromId(stevenId);
    EXPECT(RivalTrainer_GetOverlay(stevenId) == NULL);
    EXPECT(steven == &gBattlePartners[GetBattlePartnerDifficultyLevel(stevenId)][GetPartnerIdFromTrainerId(stevenId)]);
    EXPECT_EQ((u32)steven->gender, TRAINER_GENDER_MALE);
    EXPECT_EQ(steven->trainerPic, TRAINER_PIC_STEVEN);
    EXPECT_EQ((u32)steven->encounterMusic, TRAINER_ENCOUNTER_MUSIC_MALE);
    EXPECT_EQ((u32)steven->partySize, 3);
    EXPECT_EQ(steven->party[0].species, SPECIES_METANG);
    EXPECT_EQ(steven->party[1].species, SPECIES_SKARMORY);
    EXPECT_EQ(steven->party[2].species, SPECIES_AGGRON);

    FillPartnerParty(stevenId);
    {
        static const enum Species sSpecies[3] = { SPECIES_METANG, SPECIES_SKARMORY, SPECIES_AGGRON };
        static const u8 sLevels[3] = { 42, 43, 44 };

        ExpectGeneratedParty(B_TRAINER_PARTNER, sSpecies, sLevels, 3);
    }

    SetNewSystemSave(1);
    EXPECT(GetTrainerStructFromId(stevenId) == steven);
    EXPECT(RivalTrainer_GetOverlay(stevenId) == NULL);
    FillPartnerParty(stevenId);
    {
        static const enum Species sSpecies[3] = { SPECIES_METANG, SPECIES_SKARMORY, SPECIES_AGGRON };
        static const u8 sLevels[3] = { 42, 43, 44 };

        ExpectGeneratedParty(B_TRAINER_PARTNER, sSpecies, sLevels, 3);
    }

    EXPECT(RivalTrainer_GetOverlay(TRAINER_PARTNER(PARTNER_NONE)) == NULL);
    EXPECT_EQ((u32)gBattlePartners[DIFFICULTY_NORMAL][PARTNER_NONE].partySize, 0);
}

TEST("Rival trainer: partner portrait helper remains valid")
{
    SetNewSystemSave(0);

    EXPECT_EQ(GetPartnerTrainerPic(TRAINER_PARTNER(PARTNER_RIVAL)), TRAINER_PIC_BRENDAN);
    EXPECT_NE((u32)GetTrainerBackPicCoords(TRAINER_PIC_BRENDAN), 0);
    EXPECT_NE((u32)GetTrainerBackPicPalette(TRAINER_PIC_BRENDAN), 0);
    EXPECT_EQ(GetPartnerTrainerPic(TRAINER_PARTNER(PARTNER_STEVEN)), TRAINER_PIC_STEVEN);

    const struct Trainer *early = GetTrainerStructFromId(TRAINER_BRENDAN_ROUTE_103_TREECKO);
    const struct Trainer *late = GetTrainerStructFromId(TRAINER_BRENDAN_ROUTE_119_TREECKO);

    EXPECT_EQ(early->trainerPic, TRAINER_PIC_RIVAL_EARLY_FRLG);
    EXPECT_EQ(late->trainerPic, TRAINER_PIC_RIVAL_LATE_FRLG);
    EXPECT_NE((u32)GetTrainerFrontPicData(early->trainerPic), 0);
    EXPECT_NE((u32)GetTrainerFrontPicPalette(early->trainerPic), 0);
    EXPECT_NE((u32)GetTrainerFrontPicData(late->trainerPic), 0);
    EXPECT_NE((u32)GetTrainerFrontPicPalette(late->trainerPic), 0);
}
