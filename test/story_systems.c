#include <stddef.h>

#include "global.h"
#include "battle.h"
#include "battle_setup.h"
#include "dna_samples.h"
#include "enemy_snapshot.h"
#include "event_data.h"
#include "malloc.h"
#include "global.fieldmap.h"
#include "pokemon.h"
#include "special_encounters.h"
#include "story_systems.h"
#include "test/test.h"

#include "constants/battle.h"
#include "constants/battle_partner.h"
#include "constants/flags.h"
#include "constants/layouts.h"
#include "constants/opponents.h"
#include "constants/pokemon.h"
#include "constants/species.h"

// Permanent, currently unused flags: valid one-shot guards that no other test uses.
#define T_FLAG_A 0x264
#define T_FLAG_B 0x265
#define T_FLAG_C 0x266
#define T_FLAG_D 0x267
#define T_FLAG_E 0x268

// --- helpers -----------------------------------------------------------------

static void ClearParty(enum BattleTrainer trainer)
{
    memset(&gParties[trainer][0], 0, sizeof(struct Pokemon) * PARTY_SIZE);
    gPartiesCount[trainer] = 0;
}

static void MakeMon(enum BattleTrainer trainer, u8 slot, enum Species species, u8 level)
{
    CreateMon(&gParties[trainer][slot], species, level, 0, OTID_STRUCT_PLAYER_ID);
    CalculateMonStats(&gParties[trainer][slot]); // CreateMon leaves the stats uncalculated.
    if (slot + 1 > gPartiesCount[trainer])
        gPartiesCount[trainer] = slot + 1;
}

static void SetHp(enum BattleTrainer trainer, u8 slot, u16 hp)
{
    SetMonData(&gParties[trainer][slot], MON_DATA_HP, &hp);
}

static u16 GetHp(enum BattleTrainer trainer, u8 slot)
{
    return GetMonData(&gParties[trainer][slot], MON_DATA_HP);
}

// StorySystems_Init only restores friendship defaults; Renown and encounter state live in
// the same block and a test that changes them must clear the block explicitly.
static void ResetStorySave(void)
{
    memset(&gSaveBlock1Ptr->story, 0, sizeof(struct StorySystemsSave));
    StorySystems_Init();
}

// Renown is stored in both save blocks, so a test that checks a known value must clear the
// DNA block too. That also zeroes the high byte in reserved[0].
static void ResetRenownStorage(void)
{
    DnaSamples_Init();
    ResetStorySave();
}

static u8 GetRenownHighByte(void)
{
    return gSaveBlock2Ptr->pokedex.dnaSamples.reserved[0];
}

static struct BattleStruct *sSavedBattleStruct;

static void BeginFakeTrainerBattle(void)
{
    sSavedBattleStruct = gBattleStruct;
    gBattleStruct = AllocZeroed(sizeof(struct BattleStruct));
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
}

static void EndFakeTrainerBattle(void)
{
    Free(gBattleStruct);
    gBattleStruct = sSavedBattleStruct;
    gBattleTypeFlags = 0;
}

// Builds an opponent A party of two Treecko, levels the given slot to hp and marks it as
// sent out. Slot 1 stays untouched unless sentOut1 is set.
static void SetupSnapshotParty(u16 slot0Hp, u32 slot0Status, u8 sentOutMask)
{
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_TREECKO, 10);
    MakeMon(B_TRAINER_OPPONENT_A, 1, SPECIES_TREECKO, 10);
    SetHp(B_TRAINER_OPPONENT_A, 0, slot0Hp);
    SetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_STATUS, &slot0Status);
    gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].sentOut = (sentOutMask & 1) != 0;
    gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].sentOut = (sentOutMask & 2) != 0;
}

// Rebuilds the same party shape (same species order) at full health.
static void RegenerateSnapshotParty(void)
{
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_TREECKO, 10);
    MakeMon(B_TRAINER_OPPONENT_A, 1, SPECIES_TREECKO, 10);
    gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].sentOut = FALSE;
    gBattleStruct->partyState[B_TRAINER_OPPONENT_A][1].sentOut = FALSE;
}

static void StartEncounter(u16 trainerId)
{
    gSpecialVar_0x8004 = trainerId;
    StorySys_BeginEncounter();
}

// Creates a real DNA Samples encounter through the production wild-encounter hook.
// Clearing any stale battle marker first keeps each test independent.
static void StartDnaSamplesEncounter(enum Species species)
{
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
    gBattleTypeFlags = 0;
    gMapHeader.mapLayoutId = 0;
    SpecialEncounters_RegisterDefeatAfterBattle(0);
    SpecialEncounters_Debug_ForceSpecies(species);
    SpecialEncounters_TrySpawnWildMon();
}

// --- Phase 1/4.5/5: save layout ---------------------------------------------

TEST("Story systems: save layout sizes and offsets")
{
    EXPECT_EQ(sizeof(struct StorySystemsSave), 52);
    EXPECT_EQ(offsetof(struct SaveBlock1, story), 0x988);
    EXPECT_EQ(sizeof(struct DnaSamplesSave), 0x68);
    EXPECT_EQ(offsetof(struct DnaSamplesSave, enemySnapshot), 0x24);
    EXPECT_EQ(sizeof(struct EnemySnapshotPartySave), 28);
    EXPECT_EQ(sizeof(struct EnemyBattleSnapshotSave), ENEMY_SNAPSHOT_SIZE);
    EXPECT_EQ(offsetof(struct EnemyBattleSnapshotSave, trainerId), 0x38);
    EXPECT_EQ(offsetof(struct EnemyBattleSnapshotSave, encounterId), 0x3C);
    EXPECT_EQ(offsetof(struct EnemyBattleSnapshotSave, valid), 0x3D);
    EXPECT_EQ(offsetof(struct EnemyBattleSnapshotSave, identityCheck), 0x3E);
}

// --- Phase 2: friendship -----------------------------------------------------

TEST("Story systems: friendship defaults and invalid character")
{
    u8 i;

    StorySystems_Init();

    for (i = 0; i < STORY_CHAR_COUNT; i++)
    {
        EXPECT_EQ(Friendship_Get(i), STORY_FRIENDSHIP_DEFAULT);
        EXPECT_EQ(Friendship_GetBand(i), FRIENDSHIP_BAND_NEUTRAL);
    }

    EXPECT_EQ(Friendship_Get(STORY_CHAR_COUNT), 0);
    EXPECT_EQ(Friendship_GetBand(STORY_CHAR_COUNT), FRIENDSHIP_BAND_INVALID);
}

TEST("Story systems: friendship clamps to 0..100 and bands follow thresholds")
{
    static const u8 sValues[] = {0, 19, 20, 39, 40, 59, 60, 79, 80, 100};
    static const u8 sBands[] =
    {
        FRIENDSHIP_BAND_HOSTILE, FRIENDSHIP_BAND_HOSTILE,
        FRIENDSHIP_BAND_UNFRIENDLY, FRIENDSHIP_BAND_UNFRIENDLY,
        FRIENDSHIP_BAND_NEUTRAL, FRIENDSHIP_BAND_NEUTRAL,
        FRIENDSHIP_BAND_FRIENDLY, FRIENDSHIP_BAND_FRIENDLY,
        FRIENDSHIP_BAND_BEST_FRIEND, FRIENDSHIP_BAND_BEST_FRIEND,
    };
    u32 i;

    StorySystems_Init();

    EXPECT(Friendship_AddOnce(STORY_CHAR_RIVAL, -500, T_FLAG_A));
    EXPECT_EQ(Friendship_Get(STORY_CHAR_RIVAL), 0);
    EXPECT_EQ(Friendship_GetBand(STORY_CHAR_RIVAL), FRIENDSHIP_BAND_HOSTILE);

    EXPECT(Friendship_AddOnce(STORY_CHAR_RIVAL, 500, T_FLAG_B));
    EXPECT_EQ(Friendship_Get(STORY_CHAR_RIVAL), 100);
    EXPECT_EQ(Friendship_GetBand(STORY_CHAR_RIVAL), FRIENDSHIP_BAND_BEST_FRIEND);

    for (i = 0; i < ARRAY_COUNT(sValues); i++)
    {
        gSpecialVar_0x8004 = STORY_CHAR_STEVEN;
        gSpecialVar_0x8005 = sValues[i];
        StorySys_Debug_SetFriendship();
        EXPECT_EQ(Friendship_Get(STORY_CHAR_STEVEN), sValues[i]);
        EXPECT_EQ(Friendship_GetBand(STORY_CHAR_STEVEN), sBands[i]);
    }
}

TEST("Story systems: friendship one-shot guard and invalid inputs")
{
    StorySystems_Init();

    EXPECT(Friendship_AddOnce(STORY_CHAR_WALLY, 10, T_FLAG_C));
    EXPECT_EQ(Friendship_Get(STORY_CHAR_WALLY), 60);

    // Same guard flag: no second payout.
    EXPECT(!Friendship_AddOnce(STORY_CHAR_WALLY, 10, T_FLAG_C));
    EXPECT_EQ(Friendship_Get(STORY_CHAR_WALLY), 60);

    // Invalid character.
    EXPECT(!Friendship_AddOnce(STORY_CHAR_COUNT, 10, T_FLAG_D));
    // Temporary flag is not a permanent guard.
    EXPECT(!Friendship_AddOnce(STORY_CHAR_WALLY, 10, FLAG_TEMP_1));
    // Flag 0 is rejected.
    EXPECT(!Friendship_AddOnce(STORY_CHAR_WALLY, 10, 0));
}

// --- Phase 2: renown ---------------------------------------------------------

TEST("Story systems: renown is floored at zero and paid once per flag")
{
    ResetRenownStorage();
    EXPECT_EQ(Renown_Get(), 0);

    EXPECT(Renown_AddOnce(-50, T_FLAG_A));
    EXPECT_EQ(Renown_Get(), 0);

    EXPECT(Renown_AddOnce(1000, T_FLAG_B));
    EXPECT_EQ(Renown_Get(), 1000);
    EXPECT(!Renown_AddOnce(1000, T_FLAG_B));
    EXPECT_EQ(Renown_Get(), 1000);

    // The delta is s16, so the largest positive step is INT16_MAX. The value is no longer
    // limited to 16 bits, so the sum keeps growing across the old u16 limit.
    EXPECT(Renown_AddOnce(INT16_MAX, T_FLAG_C));
    EXPECT_EQ(Renown_Get(), INT16_MAX + 1000);
    EXPECT(Renown_AddOnce(INT16_MAX, T_FLAG_D));
    EXPECT_EQ(Renown_Get(), 2 * INT16_MAX + 1000);
}

TEST("Story systems: Renown_AwardEncounter pays once and rejects bad input")
{
    ResetRenownStorage();

    EXPECT(Renown_AwardEncounter(1, EVIL_OUTCOME_SOLO));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);

    EXPECT(!Renown_AwardEncounter(1, EVIL_OUTCOME_SOLO));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);

    EXPECT(!Renown_AwardEncounter(2, EVIL_OUTCOME_COUNT));
    EXPECT(!Renown_AwardEncounter(EVIL_ENCOUNTER_ID_NONE, EVIL_OUTCOME_SOLO));
    EXPECT(!Renown_AwardEncounter(99, EVIL_OUTCOME_SOLO));

    // The capture penalty is floored at zero through the same award path.
    ResetRenownStorage();
    EXPECT(Renown_AwardEncounter(2, EVIL_OUTCOME_CAPTURE));
    EXPECT_EQ(Renown_Get(), 0);
}

// --- Phase 6: 24-bit renown storage ------------------------------------------

TEST("Story systems: renown stores 24 bits across both save blocks")
{
    static const u32 sValues[] = {0, 50, 65535, 65536, 83500, 99500, STORY_RENOWN_MAX};
    u32 i;

    ResetRenownStorage();
    EXPECT_EQ(Renown_Get(), 0);
    EXPECT_EQ(gSaveBlock1Ptr->story.renown, 0);
    EXPECT_EQ(GetRenownHighByte(), 0);

    for (i = 0; i < ARRAY_COUNT(sValues); i++)
    {
        Renown_Set(sValues[i]);
        EXPECT_EQ(Renown_Get(), sValues[i]);
        EXPECT_EQ(gSaveBlock1Ptr->story.renown, sValues[i] & 0xFFFF);
        EXPECT_EQ(GetRenownHighByte(), sValues[i] >> 16);
    }

    // The halves combine into one value.
    Renown_Set(0x00ABCDEF);
    EXPECT_EQ(gSaveBlock1Ptr->story.renown, 0xCDEF);
    EXPECT_EQ(GetRenownHighByte(), 0xAB);
    EXPECT_EQ(Renown_Get(), 0x00ABCDEF);

    // 65,535 must not read back as 0xFFFF plus a stale high byte.
    Renown_Set(0x00FFFFFF);
    Renown_Set(65535);
    EXPECT_EQ(Renown_Get(), 65535);
    EXPECT_EQ(GetRenownHighByte(), 0);
}

TEST("Story systems: renown clamps at 0 and STORY_RENOWN_MAX")
{
    ResetRenownStorage();

    Renown_Set(STORY_RENOWN_MAX + 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_MAX);
    EXPECT_EQ(GetRenownHighByte(), 0xFF);
    EXPECT_EQ(gSaveBlock1Ptr->story.renown, 0xFFFF);

    // Adding past the maximum stops at the maximum.
    Renown_Add(1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_MAX);
    Renown_Add(INT16_MAX);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_MAX);

    // Subtracting below zero floors at zero instead of wrapping.
    Renown_Set(5);
    Renown_Add(-10);
    EXPECT_EQ(Renown_Get(), 0);
    EXPECT_EQ(GetRenownHighByte(), 0);

    // A high byte alone is a real value, not a sign bit.
    Renown_Set(0x00FF0000);
    Renown_Add(1000);
    EXPECT_EQ(Renown_Get(), 0x00FF03E8);
    EXPECT_EQ(GetRenownHighByte(), 0xFF);

    // Renown_AddOnce crosses the 16-bit boundary and still pays once per flag.
    Renown_Set(65530);
    EXPECT(Renown_AddOnce(100, T_FLAG_B));
    EXPECT_EQ(Renown_Get(), 65630);
    EXPECT_EQ(GetRenownHighByte(), 1);
    EXPECT(!Renown_AddOnce(100, T_FLAG_B));
    EXPECT_EQ(Renown_Get(), 65630);
}

TEST("Story systems: renown migration for new, valid and old saves")
{
    u8 i;

    // New game: both halves start at zero.
    ResetRenownStorage();
    EXPECT_EQ(Renown_Get(), 0);
    EXPECT_EQ(GetRenownHighByte(), 0);
    EXPECT_EQ(gSaveBlock2Ptr->pokedex.dnaSamples.magic, DNA_SAMPLES_MAGIC);

    // Existing save with a valid DNA block: the collection and the low 16 bits survive, and
    // the high byte is zero because this is the first version that uses it.
    DnaSamples_Init();
    EXPECT(DnaSamples_MarkDiscovered(3));
    memset(&gSaveBlock1Ptr->story, 0, sizeof(struct StorySystemsSave));
    gSaveBlock1Ptr->story.renown = 43210;
    DnaSamples_EnsureInit();
    EXPECT_EQ(Renown_Get(), 43210);
    EXPECT_EQ(GetRenownHighByte(), 0);
    EXPECT(DnaSamples_IsDiscovered(3));
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);

    // Repeating initialization must not reset either system.
    StorySystems_OnSaveLoad();
    DnaSamples_EnsureInit();
    EXPECT_EQ(Renown_Get(), 43210);
    EXPECT_EQ(GetRenownHighByte(), 0);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);

    // Old save: no DNA magic, and leftover bytes where reserved[0] now lives. The collection
    // reinitializes through the existing migration. The low 16 bits are kept and the high
    // byte becomes zero instead of the leftover 0xAA being read as Renown.
    for (i = 0; i < sizeof(struct DnaSamplesSave); i++)
        ((u8 *)&gSaveBlock2Ptr->pokedex.dnaSamples)[i] = 0xAA;
    memset(&gSaveBlock1Ptr->story, 0, sizeof(struct StorySystemsSave));
    gSaveBlock1Ptr->story.renown = 54321;
    StorySystems_OnSaveLoad();
    EXPECT_EQ(Renown_Get(), 54321);
    EXPECT_EQ(GetRenownHighByte(), 0);
    EXPECT_EQ(gSaveBlock2Ptr->pokedex.dnaSamples.magic, DNA_SAMPLES_MAGIC);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 0);
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    // A written high byte survives a load.
    Renown_Set(100000);
    EXPECT_EQ(GetRenownHighByte(), 1);
    StorySystems_OnSaveLoad();
    DnaSamples_EnsureInit();
    EXPECT_EQ(Renown_Get(), 100000);
    EXPECT_EQ(GetRenownHighByte(), 1);
}

TEST("Story systems: script specials expose renown without truncation")
{
    ResetRenownStorage();
    Renown_Set(99500); // 0x000184AC

    StorySys_GetRenown();
    EXPECT_EQ(gSpecialVar_Result, 0x84AC);
    StorySys_GetRenownHigh();
    EXPECT_EQ(gSpecialVar_Result, 1);

    // Debug setter takes the low 16 bits and the high 8 bits separately.
    gSpecialVar_0x8004 = 0xFFFF;
    gSpecialVar_0x8005 = 0xFF;
    StorySys_Debug_SetRenown();
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_MAX);

    gSpecialVar_0x8004 = 0x03E8;
    gSpecialVar_0x8005 = 0x01;
    StorySys_Debug_SetRenown();
    EXPECT_EQ(Renown_Get(), 0x0103E8);
    EXPECT_EQ(gSpecialVar_Result, 0x03E8);

    // Out-of-range high bits are ignored, so the setter cannot exceed the maximum.
    gSpecialVar_0x8004 = 0xFFFF;
    gSpecialVar_0x8005 = 0x1FF;
    StorySys_Debug_SetRenown();
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_MAX);
}

// --- Phase 3: encounter table and level scaling -------------------------------

TEST("Story systems: encounter table rows")
{
    const struct EvilEncounterDef *a = EvilEncounter_GetDef(TRAINER_GRUNT_PETALBURG_WOODS);
    const struct EvilEncounterDef *b = EvilEncounter_GetDef(TRAINER_GRUNT_RUSTURF_TUNNEL);

    EXPECT(a != NULL);
    EXPECT(b != NULL);
    EXPECT_EQ(a->encounterId, 1);
    EXPECT_EQ(a->rank, EVIL_RANK_GRUNT);
    EXPECT_EQ(b->encounterId, 2);
    EXPECT_EQ(b->rank, EVIL_RANK_GRUNT);
    EXPECT_EQ(EvilEncounter_GetDefById(1)->trainerId, TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(EvilEncounter_GetDefById(2)->trainerId, TRAINER_GRUNT_RUSTURF_TUNNEL);
    EXPECT(EvilEncounter_GetDef(TRAINER_NONE) == NULL);
    EXPECT(EvilEncounter_GetDefById(EVIL_ENCOUNTER_ID_NONE) == NULL);
    EXPECT(EvilEncounter_GetDefById(99) == NULL);
    EXPECT_EQ(StorySys_GetEncounterIdForTrainer(TRAINER_GRUNT_PETALBURG_WOODS), 1);
    EXPECT_EQ(StorySys_GetEncounterIdForTrainer(0x7FFF), EVIL_ENCOUNTER_ID_NONE);
}

TEST("Story systems: level calculation before and after badge six")
{
    StorySystems_Init();

    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_GRUNT, 20, FALSE), 22);
    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_GRUNT, 20, TRUE), 15);
    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_ADMIN, 20, TRUE), 19);
    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_BOSS, 20, TRUE), 19);
    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_GRUNT, 1, FALSE), 3);
    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_GRUNT, 3, TRUE), 1);
    EXPECT_EQ(EvilEncounter_CalculateLevel(EVIL_RANK_GRUNT, 100, FALSE), MAX_LEVEL);
}

TEST("Story systems: scaling touches only designated opponents and fills HP")
{
    StorySystems_Init();
    FlagClear(FLAG_BADGE06_GET);

    ClearParty(B_TRAINER_PLAYER);
    MakeMon(B_TRAINER_PLAYER, 0, SPECIES_TREECKO, 20);

    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ZIGZAGOON, 5);
    MakeMon(B_TRAINER_OPPONENT_A, 1, SPECIES_ZIGZAGOON, 5);

    ClearParty(B_TRAINER_OPPONENT_B);
    MakeMon(B_TRAINER_OPPONENT_B, 0, SPECIES_ZIGZAGOON, 30);

    // Pre badge six: designated grunt = highest party level + 2.
    EvilEncounter_ScaleOpponentParties(TRAINER_GRUNT_PETALBURG_WOODS, 0x7FFF, TRUE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 22);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][1], MON_DATA_LEVEL), 22);
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 0),
              GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_MAX_HP));
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 1),
              GetMonData(&gParties[B_TRAINER_OPPONENT_A][1], MON_DATA_MAX_HP));

    // The unrelated second opponent is not designated, so it keeps its level.
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_B][0], MON_DATA_LEVEL), 30);

    // Post badge six: grunt = highest - 5.
    FlagSet(FLAG_BADGE06_GET);
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ZIGZAGOON, 5);
    EvilEncounter_ScaleOpponentParties(TRAINER_GRUNT_RUSTURF_TUNNEL, TRAINER_NONE, FALSE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 15);
}

// --- Phase 4: encounter state machine ---------------------------------------

TEST("Story systems: three-bit encounter state round trip and isolation")
{
    static const u8 sIds[] = {1, 2, 3, 10, 21, 42, 63};
    u32 i;

    StorySystems_Init();

    for (i = 0; i < ARRAY_COUNT(sIds); i++)
    {
        EvilEncounter_SetState(sIds[i], (sIds[i] % 8));
        EXPECT_EQ(EvilEncounter_GetState(sIds[i]), sIds[i] % 8);
    }

    EvilEncounter_SetState(1, EVIL_ENC_FAILED_LOCKED);
    EvilEncounter_SetState(2, EVIL_ENC_CAPTURED);
    EXPECT_EQ(EvilEncounter_GetState(1), EVIL_ENC_FAILED_LOCKED);
    EXPECT_EQ(EvilEncounter_GetState(2), EVIL_ENC_CAPTURED);

    EvilEncounter_SetState(3, EVIL_ENC_RIVAL_BATTLE_PENDING);
    EXPECT_EQ(EvilEncounter_GetState(3), EVIL_ENC_RIVAL_BATTLE_PENDING);

    EvilEncounter_SetState(EVIL_ENCOUNTER_ID_NONE, EVIL_ENC_COMPLETED);
    EvilEncounter_SetState(STORY_ENC_MAX, EVIL_ENC_COMPLETED);
    EXPECT_EQ(EvilEncounter_GetState(EVIL_ENCOUNTER_ID_NONE), EVIL_ENC_NOT_STARTED);
    EXPECT_EQ(EvilEncounter_GetState(STORY_ENC_MAX), EVIL_ENC_NOT_STARTED);
}

TEST("Story systems: begin, rival help, loss, and end encounter")
{
    StorySystems_Init();
    FlagClear(B_FLAG_NO_WHITEOUT);

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, 1);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), 1);

    // Rival is neutral: rival help must be refused.
    StorySys_EnableRivalHelp();
    EXPECT_EQ(gSpecialVar_Result, FALSE);
    EXPECT(!FlagGet(B_FLAG_NO_WHITEOUT));

    // Friendly rival: rival help is allowed.
    gSpecialVar_0x8004 = STORY_CHAR_RIVAL;
    gSpecialVar_0x8005 = 80;
    StorySys_Debug_SetFriendship();
    StorySys_EnableRivalHelp();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT(FlagGet(B_FLAG_NO_WHITEOUT));

    // Solo loss records the state, clears the flag and the active encounter.
    StorySys_EncounterLost();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT_EQ(EvilEncounter_GetState(1), EVIL_ENC_SOLO_LOST);
    EXPECT(!FlagGet(B_FLAG_NO_WHITEOUT));
    EXPECT_EQ(StorySys_GetActiveEncounterId(), EVIL_ENCOUNTER_ID_NONE);

    // Nothing active: a second loss does nothing.
    StorySys_EncounterLost();
    EXPECT_EQ(gSpecialVar_Result, FALSE);

    // End encounter returns the id and clears it.
    StartEncounter(TRAINER_GRUNT_RUSTURF_TUNNEL);
    EXPECT_EQ(gSpecialVar_Result, 2);
    StorySys_EndEncounter();
    EXPECT_EQ(gSpecialVar_Result, 2);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), EVIL_ENCOUNTER_ID_NONE);
}

TEST("Story systems: battle loss clears only a matching encounter")
{
    StorySystems_Init();

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), 1);

    // An unrelated battle must leave the overworld encounter intact.
    StorySys_HandleBattleLoss(0x7FFF, TRAINER_NONE);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), 1);

    StorySys_HandleBattleLoss(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), EVIL_ENCOUNTER_ID_NONE);
}

TEST("Story systems: completing an encounter pays once and blocks re-entry")
{
    StorySystems_Init();

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, 1);

    gSpecialVar_0x8004 = EVIL_OUTCOME_SOLO;
    StorySys_CompleteEncounter();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);
    EXPECT_EQ(EvilEncounter_GetState(1), EVIL_ENC_COMPLETED);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), EVIL_ENCOUNTER_ID_NONE);

    // A resolved encounter cannot be started again.
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, EVIL_ENCOUNTER_RESULT_BLOCKED);

    // And the reward cannot be paid a second time.
    EXPECT(!Renown_AwardEncounter(1, EVIL_OUTCOME_SOLO));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);
}

// --- Phase 4.5: DNA Samples --------------------------------------------------

TEST("Story systems: DNA samples init, lookup and form mapping")
{
    s16 deoxys;
    s16 deoxysAttack;

    DnaSamples_Init();
    EXPECT_EQ(gSaveBlock2Ptr->pokedex.dnaSamples.magic, DNA_SAMPLES_MAGIC);
    EXPECT_EQ(gSaveBlock2Ptr->pokedex.dnaSamples.version, DNA_SAMPLES_VERSION);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 0);
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    EXPECT_EQ(DnaSamples_GetIndex(SPECIES_ARTICUNO), 0);
    EXPECT_EQ(DnaSamples_GetSpecies(0), SPECIES_ARTICUNO);
    EXPECT_EQ(DnaSamples_GetEntry(0)->dexNum, 144);

    deoxys = DnaSamples_GetIndex(SPECIES_DEOXYS);
    deoxysAttack = DnaSamples_GetIndex(SPECIES_DEOXYS_ATTACK);
    EXPECT(deoxys >= 0);
    EXPECT_EQ(deoxys, deoxysAttack);

    EXPECT_EQ(DnaSamples_GetIndex(SPECIES_TREECKO), -1);
    EXPECT_EQ(DnaSamples_GetIndex(NUM_SPECIES), -1);

    EXPECT(DnaSamples_GetEntry(DNA_SAMPLE_COUNT) == NULL);
    EXPECT_EQ(DnaSamples_GetSpecies(DNA_SAMPLE_COUNT), SPECIES_NONE);
    EXPECT_EQ(DnaSamples_GetCategory(DNA_SAMPLE_COUNT), DNA_SAMPLE_CATEGORY_COUNT);
    EXPECT_EQ(DnaSamples_GetFlags(DNA_SAMPLE_COUNT), 0);
}

TEST("Story systems: DNA sample bitsets, counts and event-only flags")
{
    u8 index = 5;

    DnaSamples_Init();

    EXPECT(!DnaSamples_IsDiscovered(0));
    EXPECT(DnaSamples_MarkDiscovered(0));
    EXPECT(!DnaSamples_MarkDiscovered(0));
    EXPECT(DnaSamples_IsDiscovered(0));
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    // A defeat also records the discovery.
    EXPECT(DnaSamples_MarkDefeated(index));
    EXPECT(DnaSamples_IsDefeated(index));
    EXPECT(DnaSamples_IsDiscovered(index));
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 2);
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT(!DnaSamples_MarkDefeated(index));

    EXPECT(DnaSamples_IsSpeciesDiscovered(DnaSamples_GetSpecies(index)));
    EXPECT(DnaSamples_IsSpeciesDefeated(DnaSamples_GetSpecies(index)));
    EXPECT(!DnaSamples_IsDiscovered(index + 1));
    EXPECT(!DnaSamples_IsDefeated(index - 1));

    EXPECT(!DnaSamples_MarkDiscovered(DNA_SAMPLE_COUNT));
    EXPECT(!DnaSamples_MarkDefeated(DNA_SAMPLE_COUNT));

    EXPECT(DnaSamples_IsEventOnly(DnaSamples_GetIndex(SPECIES_GROUDON)));
    EXPECT(!DnaSamples_IsRandomWildEligible(SPECIES_GROUDON));
    EXPECT(DnaSamples_IsRandomWildEligible(SPECIES_MEWTWO));
    EXPECT(!DnaSamples_IsRandomWildEligible(SPECIES_TREECKO));

    EXPECT_EQ(DnaSamples_DebugValidate(), 0);
}

// --- Phase 7: discovery registration and one-time Renown ---------------------

// The 29 confirmed Extremely Rare species from the approved table.
static const enum Species sExtremelyRareSpecies[] =
{
    SPECIES_MEW,       SPECIES_MEWTWO,    SPECIES_LUGIA,     SPECIES_HO_OH,
    SPECIES_GROUDON,   SPECIES_KYOGRE,    SPECIES_RAYQUAZA,  SPECIES_DIALGA,
    SPECIES_PALKIA,    SPECIES_GIRATINA,  SPECIES_RESHIRAM,  SPECIES_ZEKROM,
    SPECIES_KYUREM,    SPECIES_XERNEAS,   SPECIES_YVELTAL,   SPECIES_ZYGARDE,
    SPECIES_SOLGALEO,  SPECIES_LUNALA,    SPECIES_NECROZMA,  SPECIES_ZACIAN,
    SPECIES_ZAMAZENTA, SPECIES_ETERNATUS, SPECIES_CALYREX,   SPECIES_KORAIDON,
    SPECIES_MIRAIDON,  SPECIES_TERAPAGOS, SPECIES_OGERPON,   SPECIES_COSMOG,
    SPECIES_COSMOEM,
};

TEST("Story systems: every roster entry has one approved class and reward")
{
    u8 i;
    u8 cls;
    u16 common = 0;
    u16 rare = 0;
    u16 extremelyRare = 0;
    u16 arceus = 0;

    DnaSamples_Init();

    // DebugValidate also checks that every class is in range.
    EXPECT_EQ(DnaSamples_DebugValidate(), 0);

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        cls = DnaSamples_GetEntry(i)->renownClass;
        EXPECT(cls < DNA_SAMPLE_RENOWN_CLASS_COUNT);

        switch (cls)
        {
        case DNA_SAMPLE_RENOWN_COMMON:
            EXPECT_EQ(DnaSamples_GetRenownReward(i), 500);
            common++;
            break;
        case DNA_SAMPLE_RENOWN_RARE:
            EXPECT_EQ(DnaSamples_GetRenownReward(i), 750);
            rare++;
            break;
        case DNA_SAMPLE_RENOWN_EXTREMELY_RARE:
            EXPECT_EQ(DnaSamples_GetRenownReward(i), 1000);
            extremelyRare++;
            break;
        case DNA_SAMPLE_RENOWN_ARCEUS:
            EXPECT_EQ(DnaSamples_GetRenownReward(i), 2500);
            arceus++;
            break;
        }
    }

    // Pins the approved split: 54 Common, 21 Rare, 29 Extremely Rare, Arceus.
    EXPECT_EQ(common, 54);
    EXPECT_EQ(rare, 21);
    EXPECT_EQ(extremelyRare, 29);
    EXPECT_EQ(arceus, 1);

    EXPECT_EQ(DnaSamples_GetRenownReward(DnaSamples_GetIndex(SPECIES_ARCEUS)), 2500);

    for (i = 0; i < ARRAY_COUNT(sExtremelyRareSpecies); i++)
    {
        s16 index = DnaSamples_GetIndex(sExtremelyRareSpecies[i]);

        EXPECT(index >= 0);
        EXPECT_EQ(DnaSamples_GetRenownReward((u8)index), 1000);
    }

    EXPECT_EQ(DnaSamples_GetRenownReward(DnaSamples_GetIndex(SPECIES_ARTICUNO)), 500);
    EXPECT_EQ(DnaSamples_GetRenownReward(DnaSamples_GetIndex(SPECIES_NIHILEGO)), 500);
    EXPECT_EQ(DnaSamples_GetRenownReward(DnaSamples_GetIndex(SPECIES_CELEBI)), 750);
    EXPECT_EQ(DnaSamples_GetRenownReward(DNA_SAMPLE_COUNT), 0);
}

TEST("Story systems: first discovery pays once and forms share the record")
{
    DnaSamples_Init();
    ResetStorySave();

    EXPECT_EQ(Renown_Get(), 0);

    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_ARTICUNO), DNA_DISCOVERY_RESULT_NEW);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_ARTICUNO));
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);
    EXPECT_EQ(Renown_Get(), 500);

    // Repeated discovery: no second reward and no extra bit.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_ARTICUNO), DNA_DISCOVERY_RESULT_ALREADY_DISCOVERED);
    EXPECT_EQ(Renown_Get(), 500);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);

    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_ARCEUS), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(Renown_Get(), 3000);

    // An alternate form resolves to the same record as its base species.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_MEWTWO), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_MEWTWO_MEGA_Y), DNA_DISCOVERY_RESULT_ALREADY_DISCOVERED);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_MEWTWO));
    EXPECT_EQ(Renown_Get(), 4000);

    // A Mythical is Rare.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_CELEBI), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(Renown_Get(), 4750);

    // A second encounter path for an already discovered species pays nothing.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_CELEBI), DNA_DISCOVERY_RESULT_ALREADY_DISCOVERED);
    EXPECT_EQ(Renown_Get(), 4750);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 4);

    // Invalid species change no save data. A Paradox species is not in the roster.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_TREECKO), DNA_DISCOVERY_RESULT_INVALID);
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_IRON_VALIANT), DNA_DISCOVERY_RESULT_INVALID);
    EXPECT_EQ(DnaSamples_RegisterDiscovery(NUM_SPECIES), DNA_DISCOVERY_RESULT_INVALID);
    EXPECT_EQ(Renown_Get(), 4750);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 4);
    EXPECT_EQ(DnaSamples_DebugValidate(), 0);
}

// The helper is what the six scripted-wild battle start functions call. This covers the
// integration point itself; the battle outcome is not simulated here.
TEST("Story systems: scripted battle start registers discovery, ordinary battles do not")
{
    DnaSamples_Init();
    ResetStorySave();
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);

    // Scripted single wild battle (for example Articuno through setwildbattle).
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ARTICUNO, 50);
    gBattleTypeFlags = 0;
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_ARTICUNO));
    EXPECT_EQ(Renown_Get(), 500);

    // Trainer battles never register, even if the helper were called by mistake.
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ZAPDOS, 50);
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT(!DnaSamples_IsSpeciesDiscovered(SPECIES_ZAPDOS));
    EXPECT_EQ(Renown_Get(), 500);

    // A scripted wild battle against a species outside the roster registers nothing
    // (Kecleon is a scripted wild battle in the game data).
    gBattleTypeFlags = 0;
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_KECLEON, 30);
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);
    EXPECT_EQ(Renown_Get(), 500);

    // A scripted double wild battle battles both Pokémon, so both count.
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_LATIAS, 50);
    MakeMon(B_TRAINER_OPPONENT_B, 0, SPECIES_LATIOS, 50);
    gBattleTypeFlags = BATTLE_TYPE_DOUBLE;
    BattleSetup_RegisterScriptedEncounterDiscovery(TRUE);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_LATIAS));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_LATIOS));
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 3);
    EXPECT_EQ(Renown_Get(), 1500);

    gBattleTypeFlags = 0;
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
}

TEST("Story systems: discovery and Renown stay in the save blocks")
{
    DnaSamples_Init();
    ResetStorySave();

    DnaSamples_RegisterDiscovery(SPECIES_MOLTRES);

    // Both records live inside the two save blocks, so a save and a reload restore them:
    // the discovered bit is in SaveBlock2 and the Renown is split over both blocks.
    EXPECT_EQ(DnaSamples_IsSpeciesDiscovered(SPECIES_MOLTRES), TRUE);
    EXPECT_EQ(Renown_Get(), 500);
    EXPECT_EQ(Renown_Get() & 0xFFFF, gSaveBlock1Ptr->story.renown);
    EXPECT_EQ(Renown_Get() >> 16, GetRenownHighByte());

    // Reading again after a fresh lazy check (the load path) keeps both values.
    StorySystems_OnSaveLoad();
    EXPECT_EQ(DnaSamples_IsSpeciesDiscovered(SPECIES_MOLTRES), TRUE);
    EXPECT_EQ(Renown_Get(), 500);
}

// --- Phase 5/5.1: enemy snapshot ---------------------------------------------

TEST("Story systems: enemy snapshot captures entered slots on a loss")
{
    struct EnemyBattleSnapshotSave *snap;

    StorySystems_Init();
    DnaSamples_Init();
    BeginFakeTrainerBattle();

    SetupSnapshotParty(5, STATUS1_POISON, 1);

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, 1);

    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);

    EXPECT(EnemySnapshot_IsValidFor(1));
    EXPECT_EQ(EnemySnapshot_DebugValidate(), 0);

    snap = &gSaveBlock2Ptr->pokedex.dnaSamples.enemySnapshot;
    EXPECT_EQ(snap->valid, ENEMY_SNAPSHOT_VALID_MAGIC);
    EXPECT_EQ(snap->encounterId, 1);
    EXPECT_EQ(snap->trainerId[0], TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(snap->party[0].partyCount, 2);
    EXPECT_EQ(snap->party[0].enteredMask, 1);
    EXPECT_EQ(snap->party[0].hp[0], 5);
    EXPECT_EQ(snap->party[0].status[0], STATUS1_POISON);
    // Slot 1 never entered: nothing is stored for it.
    EXPECT_EQ(snap->party[0].hp[1], 0);
    EXPECT_EQ(snap->party[1].partyCount, 0);

    EndFakeTrainerBattle();
}

TEST("Story systems: enemy snapshot restores HP and status, fainted stays fainted")
{
    struct EnemyBattleSnapshotSave *snap;

    StorySystems_Init();
    DnaSamples_Init();
    BeginFakeTrainerBattle();

    // Slot 0 entered and fainted while poisoned; slot 1 entered and survived at 7 HP.
    SetupSnapshotParty(0, STATUS1_POISON, 3);
    SetHp(B_TRAINER_OPPONENT_A, 1, 7);

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);
    EXPECT(EnemySnapshot_IsValidFor(1));

    RegenerateSnapshotParty();
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 0),
              GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_MAX_HP));

    EXPECT_EQ(EnemySnapshot_TryRestore(1, TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE),
              ENEMY_SNAPSHOT_RESTORE_SUCCESS);
    EXPECT_EQ(EnemySnapshot_GetLastRestoreResult(), ENEMY_SNAPSHOT_RESTORE_SUCCESS);

    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 0), 0);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_STATUS), 0);
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 1), 7);

    snap = &gSaveBlock2Ptr->pokedex.dnaSamples.enemySnapshot;
    EXPECT_EQ(snap->party[0].enteredMask, 3);

    EndFakeTrainerBattle();
}

TEST("Story systems: enemy snapshot leaves unentered slots untouched")
{
    StorySystems_Init();
    DnaSamples_Init();
    BeginFakeTrainerBattle();

    // Only slot 0 entered; slot 1 stayed at full HP.
    SetupSnapshotParty(4, 0, 1);

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);

    RegenerateSnapshotParty();
    SetHp(B_TRAINER_OPPONENT_A, 1, 3); // fresh attempt left slot 1 damaged

    EXPECT_EQ(EnemySnapshot_TryRestore(1, TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE),
              ENEMY_SNAPSHOT_RESTORE_SUCCESS);
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 0), 4);
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 1), 3);

    EndFakeTrainerBattle();
}

TEST("Story systems: enemy snapshot rejects mismatches and writes nothing")
{
    struct EnemyBattleSnapshotSave *snap;
    u16 maxHp;

    StorySystems_Init();
    DnaSamples_Init();
    BeginFakeTrainerBattle();

    SetupSnapshotParty(5, STATUS1_POISON, 1);
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);
    EXPECT(EnemySnapshot_IsValidFor(1));

    // Different species sequence: identity mismatch, nothing written.
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ZIGZAGOON, 10);
    maxHp = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_MAX_HP);
    EXPECT_EQ(EnemySnapshot_TryRestore(1, TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE),
              ENEMY_SNAPSHOT_RESTORE_MISMATCH);
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 0), maxHp);

    // Wrong trainer id for the same encounter: mismatch, nothing written.
    RegenerateSnapshotParty();
    EXPECT_EQ(EnemySnapshot_TryRestore(1, TRAINER_GRUNT_RUSTURF_TUNNEL, TRAINER_NONE),
              ENEMY_SNAPSHOT_RESTORE_MISMATCH);
    EXPECT_EQ(GetHp(B_TRAINER_OPPONENT_A, 0),
              GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_MAX_HP));

    // Another encounter id: this snapshot is not ours, so NONE and it stays valid.
    EXPECT_EQ(EnemySnapshot_TryRestore(2, TRAINER_GRUNT_RUSTURF_TUNNEL, TRAINER_NONE),
              ENEMY_SNAPSHOT_RESTORE_NONE);
    EXPECT(EnemySnapshot_IsValidFor(1));

    // No snapshot at all.
    EnemySnapshot_ClearAll();
    snap = &gSaveBlock2Ptr->pokedex.dnaSamples.enemySnapshot;
    EXPECT_EQ(snap->valid, 0);
    EXPECT_EQ(EnemySnapshot_TryRestore(1, TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE),
              ENEMY_SNAPSHOT_RESTORE_NONE);

    EndFakeTrainerBattle();
}

TEST("Story systems: a second encounter loss keeps the first pending snapshot")
{
    struct EnemyBattleSnapshotSave *snap;

    StorySystems_Init();
    DnaSamples_Init();
    BeginFakeTrainerBattle();

    // First unresolved encounter loses: snapshot stored.
    SetupSnapshotParty(5, 0, 1);
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);
    EXPECT(EnemySnapshot_IsValidFor(1));

    // Second unresolved encounter loses: the pending snapshot must survive.
    StorySys_EndEncounter();
    StartEncounter(TRAINER_GRUNT_RUSTURF_TUNNEL);
    EXPECT_EQ(gSpecialVar_Result, 2);
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_TREECKO, 10);
    SetHp(B_TRAINER_OPPONENT_A, 0, 4);
    gBattleStruct->partyState[B_TRAINER_OPPONENT_A][0].sentOut = TRUE;
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_RUSTURF_TUNNEL, TRAINER_NONE, B_OUTCOME_LOST);

    snap = &gSaveBlock2Ptr->pokedex.dnaSamples.enemySnapshot;
    EXPECT(EnemySnapshot_IsValidFor(1));
    EXPECT(!EnemySnapshot_IsValidFor(2));
    EXPECT_EQ(snap->party[0].hp[0], 5);

    // A win for its own encounter clears the pending snapshot.
    StorySys_EndEncounter();
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_WON);
    EXPECT(!EnemySnapshot_IsValidFor(1));

    // Resolving an encounter clears its snapshot too.
    SetupSnapshotParty(5, 0, 1);
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);
    EXPECT(EnemySnapshot_IsValidFor(1));
    EvilEncounter_SetState(1, EVIL_ENC_COMPLETED);
    EXPECT(!EnemySnapshot_IsValidFor(1));

    EndFakeTrainerBattle();
}

TEST("Story systems: snapshot is not captured for unrelated battles")
{
    StorySystems_Init();
    DnaSamples_Init();
    BeginFakeTrainerBattle();

    SetupSnapshotParty(5, 0, 1);

    // No active encounter and no designated trainer.
    EnemySnapshot_CaptureAfterBattle(0x7FFF, TRAINER_NONE, B_OUTCOME_LOST);
    EXPECT(!EnemySnapshot_IsValidFor(1));
    EXPECT_EQ(gSaveBlock2Ptr->pokedex.dnaSamples.enemySnapshot.valid, 0);

    // Designated trainer, but the battle is not a trainer battle.
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    gBattleTypeFlags = 0;
    EnemySnapshot_CaptureAfterBattle(TRAINER_GRUNT_PETALBURG_WOODS, TRAINER_NONE, B_OUTCOME_LOST);
    EXPECT(!EnemySnapshot_IsValidFor(1));

    EndFakeTrainerBattle();
}

// --- Assisted battle (rival partner) ----------------------------------------

TEST("Story systems: solo loss allows a retry that pays the assisted Renown row")
{
    ResetStorySave();
    DnaSamples_Init();

    // The rival partner id exists and stays inside the partner table.
    EXPECT(PARTNER_RIVAL > PARTNER_NONE);
    EXPECT(PARTNER_RIVAL < PARTNER_COUNT);

    // First attempt is solo and is lost.
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, EVIL_ENCOUNTER_PETALBURG_WOODS);
    StorySys_EncounterLost();
    EXPECT_EQ(EvilEncounter_GetState(EVIL_ENCOUNTER_PETALBURG_WOODS), EVIL_ENC_SOLO_LOST);
    EXPECT_EQ(StorySys_GetActiveEncounterId(), EVIL_ENCOUNTER_ID_NONE);

    // A retry re-enters the same encounter and the rival can join it once friendship is
    // inside the Friendly band.
    gSpecialVar_0x8004 = STORY_CHAR_RIVAL;
    gSpecialVar_0x8005 = 60;
    StorySys_Debug_SetFriendship();
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, EVIL_ENCOUNTER_PETALBURG_WOODS);
    StorySys_EnableRivalHelp();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT(FlagGet(B_FLAG_NO_WHITEOUT));

    // The assisted win pays the assisted row, not the solo row.
    gSpecialVar_0x8004 = EVIL_OUTCOME_ASSISTED;
    StorySys_CompleteEncounter();
    EXPECT_EQ(gSpecialVar_Result, TRUE);
    EXPECT_EQ(EvilEncounter_GetState(EVIL_ENCOUNTER_PETALBURG_WOODS), EVIL_ENC_COMPLETED);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_ASSISTED);
    EXPECT(!FlagGet(B_FLAG_NO_WHITEOUT));

    // The completed encounter cannot be paid again.
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, EVIL_ENCOUNTER_RESULT_BLOCKED);
}

TEST("Story systems: debug reset re-opens a completed encounter")
{
    ResetStorySave();
    DnaSamples_Init();

    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    gSpecialVar_0x8004 = EVIL_OUTCOME_SOLO;
    StorySys_CompleteEncounter();
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);

    // Unknown ids are rejected and change nothing.
    gSpecialVar_0x8004 = 99;
    StorySys_Debug_ResetEncounter();
    EXPECT_EQ(gSpecialVar_Result, 0xFFFF);

    // The reset clears the state and the reward bit but keeps Renown.
    gSpecialVar_0x8004 = EVIL_ENCOUNTER_PETALBURG_WOODS;
    StorySys_Debug_ResetEncounter();
    EXPECT_EQ(gSpecialVar_Result, EVIL_ENC_NOT_STARTED);
    EXPECT_EQ(EvilEncounter_GetState(EVIL_ENCOUNTER_PETALBURG_WOODS), EVIL_ENC_NOT_STARTED);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);

    // The encounter can be won again, and the assisted row is paid on top.
    StartEncounter(TRAINER_GRUNT_PETALBURG_WOODS);
    EXPECT_EQ(gSpecialVar_Result, EVIL_ENCOUNTER_PETALBURG_WOODS);
    gSpecialVar_0x8004 = EVIL_OUTCOME_ASSISTED;
    StorySys_CompleteEncounter();
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO + STORY_RENOWN_GRUNT_ASSISTED);
}

// --- Phase 8: special encounters --------------------------------------------

// The category roll is a pure function of one number, so the exact rates are checked
// without random rolls: every one of the 10,000 possible rolls is classified once.
TEST("Story systems: special encounter rates are exact and exclusive")
{
    u16 counts[SPECIAL_ENCOUNTER_CLASS_NONE + 1] = {0};
    u32 roll;

    for (roll = 0; roll < SPECIAL_ENCOUNTER_RATE_MAX; roll++)
        counts[SpecialEncounters_GetClassForRoll(roll)]++;

    EXPECT_EQ(counts[DNA_SAMPLE_RENOWN_COMMON], SPECIAL_ENCOUNTER_RATE_COMMON);
    EXPECT_EQ(counts[DNA_SAMPLE_RENOWN_RARE], SPECIAL_ENCOUNTER_RATE_RARE);
    EXPECT_EQ(counts[DNA_SAMPLE_RENOWN_EXTREMELY_RARE], SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE);
    EXPECT_EQ(counts[DNA_SAMPLE_RENOWN_ARCEUS], SPECIAL_ENCOUNTER_RATE_ARCEUS);
    EXPECT_EQ(counts[SPECIAL_ENCOUNTER_CLASS_NONE], SPECIAL_ENCOUNTER_RATE_MAX - SPECIAL_ENCOUNTER_RATE_TOTAL);

    // 5%, 3%, 1.99%, 0.01%, and 10% total. No roll belongs to two categories.
    EXPECT_EQ(SPECIAL_ENCOUNTER_RATE_COMMON * 100, 5 * SPECIAL_ENCOUNTER_RATE_MAX);
    EXPECT_EQ(SPECIAL_ENCOUNTER_RATE_RARE * 100, 3 * SPECIAL_ENCOUNTER_RATE_MAX);
    EXPECT_EQ(SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE * 10000, 199 * SPECIAL_ENCOUNTER_RATE_MAX);
    EXPECT_EQ(SPECIAL_ENCOUNTER_RATE_ARCEUS * 10000, 1 * SPECIAL_ENCOUNTER_RATE_MAX);
    EXPECT_EQ(SPECIAL_ENCOUNTER_RATE_TOTAL * 100, 10 * SPECIAL_ENCOUNTER_RATE_MAX);

    // The category boundaries, including the one roll that is Arceus alone.
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(0), DNA_SAMPLE_RENOWN_COMMON);
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(SPECIAL_ENCOUNTER_RATE_COMMON - 1), DNA_SAMPLE_RENOWN_COMMON);
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(SPECIAL_ENCOUNTER_RATE_COMMON), DNA_SAMPLE_RENOWN_RARE);
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(SPECIAL_ENCOUNTER_RATE_COMMON + SPECIAL_ENCOUNTER_RATE_RARE), DNA_SAMPLE_RENOWN_EXTREMELY_RARE);
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(SPECIAL_ENCOUNTER_RATE_COMMON + SPECIAL_ENCOUNTER_RATE_RARE + SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE), DNA_SAMPLE_RENOWN_ARCEUS);
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(SPECIAL_ENCOUNTER_RATE_TOTAL), SPECIAL_ENCOUNTER_CLASS_NONE);
    EXPECT_EQ(SpecialEncounters_GetClassForRoll(SPECIAL_ENCOUNTER_RATE_MAX - 1), SPECIAL_ENCOUNTER_CLASS_NONE);
}

TEST("Story systems: every category picks its own species uniformly")
{
    u8 renownClass;
    u16 seen = 0;

    EXPECT_EQ(SpecialEncounters_GetClassSpeciesCount(DNA_SAMPLE_RENOWN_COMMON), 54);
    EXPECT_EQ(SpecialEncounters_GetClassSpeciesCount(DNA_SAMPLE_RENOWN_RARE), 21);
    EXPECT_EQ(SpecialEncounters_GetClassSpeciesCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE), 29);
    EXPECT_EQ(SpecialEncounters_GetClassSpeciesCount(DNA_SAMPLE_RENOWN_ARCEUS), 1);
    EXPECT_EQ(SpecialEncounters_GetClassSpecies(DNA_SAMPLE_RENOWN_ARCEUS, 0), SPECIES_ARCEUS);
    EXPECT_EQ(SpecialEncounters_GetClassSpecies(DNA_SAMPLE_RENOWN_ARCEUS, 1), SPECIES_NONE);

    for (renownClass = 0; renownClass < DNA_SAMPLE_RENOWN_CLASS_COUNT; renownClass++)
    {
        u16 count = SpecialEncounters_GetClassSpeciesCount(renownClass);
        u16 i, j;

        EXPECT(count > 0);
        for (i = 0; i < count; i++)
        {
            enum Species species = SpecialEncounters_GetClassSpecies(renownClass, i);

            EXPECT(species != SPECIES_NONE);
            EXPECT_EQ(SpecialEncounters_GetSpeciesClass(species), renownClass);
            EXPECT(SpecialEncounters_IsUncatchable(species));

            // No species appears twice in one category, so an index is a uniform pick.
            for (j = i + 1; j < count; j++)
                EXPECT(SpecialEncounters_GetClassSpecies(renownClass, j) != species);
        }
        seen += count;
    }

    // The four categories cover the 105 approved species exactly once.
    EXPECT_EQ(seen, DNA_SAMPLE_COUNT);
    EXPECT_EQ(SpecialEncounters_GetSpeciesClass(SPECIES_TREECKO), SPECIAL_ENCOUNTER_CLASS_NONE);
    EXPECT(!SpecialEncounters_IsUncatchable(SPECIES_TREECKO));
}

TEST("Story systems: random special encounter is level 100 and pays once")
{
    ResetRenownStorage();
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
    gMapHeader.mapLayoutId = 0;

    EXPECT(SpecialEncounters_Debug_ForceSpecies(SPECIES_ARTICUNO));
    EXPECT_EQ(SpecialEncounters_TrySpawnWildMon(), SPECIES_ARTICUNO);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 100);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_ARTICUNO));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON);
    EXPECT_EQ(SpecialEncounters_Debug_GetForcedSpecies(), SPECIES_NONE);

    // The same species spawns again because discovery does not block a random encounter,
    // and the already paid reward is not paid a second time.
    EXPECT(SpecialEncounters_Debug_ForceSpecies(SPECIES_ARTICUNO));
    EXPECT_EQ(SpecialEncounters_TrySpawnWildMon(), SPECIES_ARTICUNO);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);

    // Arceus uses its own reward, not the Extremely Rare one.
    EXPECT(SpecialEncounters_Debug_ForceSpecies(SPECIES_ARCEUS));
    EXPECT_EQ(SpecialEncounters_TrySpawnWildMon(), SPECIES_ARCEUS);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON + STORY_RENOWN_DISCOVERY_ARCEUS);

    // Only roster species can be forced.
    EXPECT(!SpecialEncounters_Debug_ForceSpecies(SPECIES_TREECKO));
    EXPECT_EQ(SpecialEncounters_Debug_GetForcedSpecies(), SPECIES_NONE);

    // A Battle Pike encounter is not replaced, and the request stays armed for the next
    // real wild encounter.
    gMapHeader.mapLayoutId = LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS;
    EXPECT(SpecialEncounters_Debug_ForceSpecies(SPECIES_MEWTWO));
    EXPECT_EQ(SpecialEncounters_TrySpawnWildMon(), SPECIES_NONE);
    EXPECT_EQ(SpecialEncounters_Debug_GetForcedSpecies(), SPECIES_MEWTWO);

    gMapHeader.mapLayoutId = 0;
    EXPECT(!SpecialEncounters_Debug_ForceSpecies(SPECIES_NONE));
    EXPECT_EQ(SpecialEncounters_Debug_GetForcedSpecies(), SPECIES_NONE);
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
}

TEST("Story systems: level 100 applies to specials only")
{
    ClearParty(B_TRAINER_OPPONENT_A);

    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ARTICUNO, 50);
    SpecialEncounters_EnforceLevel(&gParties[B_TRAINER_OPPONENT_A][0]);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 100);

    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_TREECKO, 5);
    SpecialEncounters_EnforceLevel(&gParties[B_TRAINER_OPPONENT_A][0]);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 5);

    // Groudon follows the same rule as every other special species.
    MakeMon(B_TRAINER_OPPONENT_A, 1, SPECIES_GROUDON, 45);
    SpecialEncounters_EnforceLevel(&gParties[B_TRAINER_OPPONENT_A][1]);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][1], MON_DATA_LEVEL), 100);

    ClearParty(B_TRAINER_OPPONENT_A);
}

TEST("Story systems: scripted special encounter shares level 100 and the one-time reward")
{
    ResetRenownStorage();
    ClearParty(B_TRAINER_OPPONENT_A);

    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_LUGIA, 40);
    gBattleTypeFlags = 0;
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_EXTREMELY_RARE);

    // A retry, a second scripted path or a random encounter cannot pay again.
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_EXTREMELY_RARE);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);

    // An ordinary scripted wild battle keeps its own level and pays nothing.
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_KECLEON, 30);
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 30);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_EXTREMELY_RARE);

    // Every other wild battle start (roamer, mass outbreak) uses the same preparation.
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_LATIOS, 40);
    BattleSetup_PrepareEncounterPokemon(FALSE);
    EXPECT_EQ(GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_LEVEL), 100);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_EXTREMELY_RARE + STORY_RENOWN_DISCOVERY_COMMON);

    ClearParty(B_TRAINER_OPPONENT_A);
}

// --- Phase 9: DNA Samples defeat registration -------------------------------

TEST("Story systems: DNA Samples Legendary defeated registers defeat")
{
    ResetRenownStorage();

    StartDnaSamplesEncounter(SPECIES_ARTICUNO);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_ARTICUNO));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_ARTICUNO));

    EXPECT(SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_ARTICUNO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON);
}

TEST("Story systems: DNA Samples Mythical defeated registers defeat")
{
    ResetRenownStorage();

    StartDnaSamplesEncounter(SPECIES_CELEBI);
    EXPECT(SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_CELEBI));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_CELEBI));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_RARE);
}

TEST("Story systems: DNA Samples Ultra Beast defeated registers defeat")
{
    ResetRenownStorage();

    StartDnaSamplesEncounter(SPECIES_NIHILEGO);
    EXPECT(SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_NIHILEGO));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_NIHILEGO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON);
}

TEST("Story systems: running away leaves the species discovered but not defeated")
{
    static const u32 sNoDefeatOutcomes[] =
    {
        B_OUTCOME_RAN, B_OUTCOME_PLAYER_TELEPORTED, B_OUTCOME_MON_FLED, B_OUTCOME_FORFEITED,
    };
    u32 i;

    ResetRenownStorage();

    for (i = 0; i < ARRAY_COUNT(sNoDefeatOutcomes); i++)
    {
        StartDnaSamplesEncounter(SPECIES_MEWTWO);
        EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(sNoDefeatOutcomes[i]));
        EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_MEWTWO));
        EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_MEWTWO));
        EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);
    }

    // Repeated encounters still pay the discovery reward only once.
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_EXTREMELY_RARE);
}

TEST("Story systems: losing a DNA Samples battle does not register defeat")
{
    ResetRenownStorage();

    StartDnaSamplesEncounter(SPECIES_CELEBI);
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_LOST));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_CELEBI));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_CELEBI));

    StartDnaSamplesEncounter(SPECIES_CELEBI);
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_DREW));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_CELEBI));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_CELEBI));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_RARE);
}

TEST("Story systems: ordinary and trainer battles register no DNA defeat")
{
    ResetRenownStorage();
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
    gBattleTypeFlags = 0;
    SpecialEncounters_RegisterDefeatAfterBattle(0);

    // An ordinary wild battle is never a DNA Samples encounter.
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_POOCHYENA, 5);
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    // A roster species in an ordinary battle without DNA generation is not marked.
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_ARTICUNO, 5);
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_ARTICUNO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    // A trainer battle never marks a defeat even if a DNA marker were still armed.
    StartDnaSamplesEncounter(SPECIES_ARTICUNO);
    gBattleTypeFlags = BATTLE_TYPE_TRAINER;
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_ARTICUNO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    gBattleTypeFlags = 0;
    ClearParty(B_TRAINER_OPPONENT_A);
}

TEST("Story systems: static Legendary battle registers discovery but no defeat")
{
    ResetRenownStorage();
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
    gBattleTypeFlags = 0;
    SpecialEncounters_RegisterDefeatAfterBattle(0);

    // This is the production scripted-wild path used by static Legendary encounters.
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_LUGIA, 40);
    BattleSetup_RegisterScriptedEncounterDiscovery(FALSE);
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_LUGIA));
    EXPECT(SpecialEncounters_IsCurrentBattleSpecial());

    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_LUGIA));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_LUGIA));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_EXTREMELY_RARE);

    ClearParty(B_TRAINER_OPPONENT_A);
}

TEST("Story systems: repeated defeat registration is safe and pays nothing")
{
    ResetRenownStorage();

    StartDnaSamplesEncounter(SPECIES_ARTICUNO);
    EXPECT(SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_ARTICUNO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON);

    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(!DnaSamples_MarkDefeated((u8)DnaSamples_GetIndex(SPECIES_ARTICUNO)));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_ARTICUNO));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_ARTICUNO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT_EQ(DnaSamples_GetDiscoveredCount(), 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_COMMON);
    EXPECT_EQ(DnaSamples_DebugValidate(), 0);
}

TEST("Story systems: defeated status persists in the save block")
{
    struct DnaSamplesSave saved;
    s16 index;

    ResetRenownStorage();

    StartDnaSamplesEncounter(SPECIES_CELEBI);
    EXPECT(SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_CELEBI));
    index = DnaSamples_GetIndex(SPECIES_CELEBI);
    EXPECT(index >= 0);

    // The defeated bit is stored in the save struct, not in session state.
    saved = gSaveBlock2Ptr->pokedex.dnaSamples;
    EXPECT_EQ(saved.magic, DNA_SAMPLES_MAGIC);
    EXPECT((saved.defeated[index >> 3] >> (index & 7)) & 1);

    // Simulate a reload: RAM is replaced by the stored block, then the load init runs.
    memset(&gSaveBlock2Ptr->pokedex.dnaSamples, 0, sizeof(struct DnaSamplesSave));
    gSaveBlock2Ptr->pokedex.dnaSamples = saved;
    DnaSamples_EnsureInit();
    StorySystems_OnSaveLoad();

    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_CELEBI));
    EXPECT(DnaSamples_IsSpeciesDefeated(SPECIES_CELEBI));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_DISCOVERY_RARE);

    // The per-battle marker is gone after a reload, so no stale defeat is recorded.
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 1);
}

TEST("Story systems: undiscovered or invalid species defeat handling is safe")
{
    s16 mewtwoIndex = DnaSamples_GetIndex(SPECIES_MEWTWO);

    ResetRenownStorage();
    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
    gBattleTypeFlags = 0;
    SpecialEncounters_RegisterDefeatAfterBattle(0);

    // No DNA encounter is active: a completed battle registers nothing.
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    // Out-of-range indexes and species are rejected by the existing APIs.
    EXPECT(!DnaSamples_MarkDefeated(DNA_SAMPLE_COUNT));
    EXPECT(!DnaSamples_IsDefeated(DNA_SAMPLE_COUNT));
    EXPECT(!DnaSamples_IsSpeciesDefeated(NUM_SPECIES));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_NONE));
    EXPECT_EQ(DnaSamples_RegisterDiscovery(NUM_SPECIES), DNA_DISCOVERY_RESULT_INVALID);
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    // A DNA encounter with no enemy Pokémon ends without a defeat.
    StartDnaSamplesEncounter(SPECIES_MEWTWO);
    EXPECT(mewtwoIndex >= 0);
    ClearParty(B_TRAINER_OPPONENT_A);
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(DnaSamples_IsSpeciesDiscovered(SPECIES_MEWTWO));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_MEWTWO));

    // The actual opponent must still match the DNA encounter that was created.
    StartDnaSamplesEncounter(SPECIES_MEWTWO);
    ClearParty(B_TRAINER_OPPONENT_A);
    MakeMon(B_TRAINER_OPPONENT_A, 0, SPECIES_POOCHYENA, 5);
    EXPECT(!SpecialEncounters_RegisterDefeatAfterBattle(B_OUTCOME_WON));
    EXPECT(!DnaSamples_IsSpeciesDefeated(SPECIES_MEWTWO));
    EXPECT_EQ(DnaSamples_GetDefeatedCount(), 0);

    ClearParty(B_TRAINER_OPPONENT_A);
    ClearParty(B_TRAINER_OPPONENT_B);
    gBattleTypeFlags = 0;
}

// --- Phase 8.5: DNA Samples collection read-only helpers ---------------------

static u8 sClassMembersSeen[DNA_SAMPLE_COUNT];

TEST("Story systems: DNA sample renown class counts")
{
    u16 total = 0;

    DnaSamples_Init();

    // The approved split: 54 Common, 21 Rare, 29 Extremely Rare, 1 Arceus.
    EXPECT_EQ(DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_COMMON), 54);
    EXPECT_EQ(DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_RARE), 21);
    EXPECT_EQ(DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE), 29);
    EXPECT_EQ(DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_ARCEUS), 1);

    total = DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_COMMON)
          + DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_RARE)
          + DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE)
          + DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_ARCEUS);
    EXPECT_EQ(total, DNA_SAMPLE_COUNT);

    // An invalid class has no members and no discoveries.
    EXPECT_EQ(DnaSamples_GetClassCount(DNA_SAMPLE_RENOWN_CLASS_COUNT), 0);
    EXPECT_EQ(DnaSamples_GetClassCount(0xFF), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_CLASS_COUNT), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(0xFF), 0);
}

TEST("Story systems: DNA sample renown class member access")
{
    u8 cls;

    DnaSamples_Init();

    for (cls = 0; cls < DNA_SAMPLE_RENOWN_CLASS_COUNT; cls++)
    {
        u16 count = DnaSamples_GetClassCount(cls);
        u16 position = 0;
        u16 member;
        u8 i;

        memset(sClassMembersSeen, 0, sizeof(sClassMembersSeen));

        // Members come back in roster (national dex) order and belong to the class.
        for (i = 0; i < DNA_SAMPLE_COUNT; i++)
        {
            s16 index;
            u16 species;

            if (DnaSamples_GetRenownClass(i) != cls)
                continue;

            species = DnaSamples_GetClassMember(cls, position);
            EXPECT_EQ(species, DnaSamples_GetSpecies(i));

            index = DnaSamples_GetIndex(species);
            EXPECT(index >= 0);
            EXPECT_EQ(DnaSamples_GetRenownClass((u8)index), cls);

            // No species appears twice inside one class.
            EXPECT(!sClassMembersSeen[index]);
            sClassMembersSeen[index] = TRUE;

            position++;
        }

        EXPECT_EQ(position, count);

        // Every valid member index returns a species, and nothing past the end does.
        for (member = 0; member < count; member++)
            EXPECT(DnaSamples_GetClassMember(cls, member) != SPECIES_NONE);

        EXPECT_EQ(DnaSamples_GetClassMember(cls, count), SPECIES_NONE);
        EXPECT_EQ(DnaSamples_GetClassMember(cls, (s16)(count + 100)), SPECIES_NONE);
        EXPECT_EQ(DnaSamples_GetClassMember(cls, -1), SPECIES_NONE);
    }

    // Invalid classes never return a species.
    EXPECT_EQ(DnaSamples_GetClassMember(DNA_SAMPLE_RENOWN_CLASS_COUNT, 0), SPECIES_NONE);
    EXPECT_EQ(DnaSamples_GetClassMember(0xFF, 0), SPECIES_NONE);
}

TEST("Story systems: DNA sample renown class discovery counts")
{
    u16 total;

    ResetRenownStorage();

    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_RARE), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_ARCEUS), 0);

    // One discovery raises only its own class.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_ARTICUNO), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON), 1);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_RARE), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE), 0);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_ARCEUS), 0);

    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_CELEBI), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON), 1);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_RARE), 1);

    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_MEWTWO), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON), 1);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE), 1);

    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_ARCEUS), DNA_DISCOVERY_RESULT_NEW);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON), 1);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_ARCEUS), 1);

    // A repeated discovery, a direct mark and a defeat cannot inflate a class count.
    EXPECT_EQ(DnaSamples_RegisterDiscovery(SPECIES_ARTICUNO), DNA_DISCOVERY_RESULT_ALREADY_DISCOVERED);
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON), 1);
    EXPECT(!DnaSamples_MarkDiscovered(DnaSamples_GetIndex(SPECIES_ARCEUS)));
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_ARCEUS), 1);
    EXPECT(!DnaSamples_MarkDiscovered(DnaSamples_GetIndex(SPECIES_CELEBI)));
    EXPECT(DnaSamples_MarkDefeated(DnaSamples_GetIndex(SPECIES_CELEBI)));
    EXPECT(!DnaSamples_MarkDefeated(DnaSamples_GetIndex(SPECIES_CELEBI)));
    EXPECT_EQ(DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_RARE), 1);

    // The class counts add up to the overall discovered count.
    total = DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_COMMON)
          + DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_RARE)
          + DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_EXTREMELY_RARE)
          + DnaSamples_GetClassDiscoveredCount(DNA_SAMPLE_RENOWN_ARCEUS);
    EXPECT_EQ(total, 4);
    EXPECT_EQ(total, DnaSamples_GetDiscoveredCount());
}
