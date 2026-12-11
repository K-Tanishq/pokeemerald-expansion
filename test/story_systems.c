#include <stddef.h>

#include "global.h"
#include "battle.h"
#include "dna_samples.h"
#include "enemy_snapshot.h"
#include "event_data.h"
#include "malloc.h"
#include "pokemon.h"
#include "story_systems.h"
#include "test/test.h"

#include "constants/battle.h"
#include "constants/battle_partner.h"
#include "constants/flags.h"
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
    StorySystems_Init();
    EXPECT_EQ(Renown_Get(), 0);

    EXPECT(Renown_AddOnce(-50, T_FLAG_A));
    EXPECT_EQ(Renown_Get(), 0);

    EXPECT(Renown_AddOnce(1000, T_FLAG_B));
    EXPECT_EQ(Renown_Get(), 1000);
    EXPECT(!Renown_AddOnce(1000, T_FLAG_B));
    EXPECT_EQ(Renown_Get(), 1000);

    // The delta is s16, so the largest positive step is INT16_MAX; the sum is not clamped
    // yet, and the next step reaches STORY_RENOWN_MAX.
    EXPECT(Renown_AddOnce(INT16_MAX, T_FLAG_C));
    EXPECT_EQ(Renown_Get(), INT16_MAX + 1000);
    EXPECT(Renown_AddOnce(INT16_MAX, T_FLAG_D));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_MAX);
}

TEST("Story systems: Renown_AwardEncounter pays once and rejects bad input")
{
    StorySystems_Init();

    EXPECT(Renown_AwardEncounter(1, EVIL_OUTCOME_SOLO));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);

    EXPECT(!Renown_AwardEncounter(1, EVIL_OUTCOME_SOLO));
    EXPECT_EQ(Renown_Get(), STORY_RENOWN_GRUNT_SOLO);

    EXPECT(!Renown_AwardEncounter(2, EVIL_OUTCOME_COUNT));
    EXPECT(!Renown_AwardEncounter(EVIL_ENCOUNTER_ID_NONE, EVIL_OUTCOME_SOLO));
    EXPECT(!Renown_AwardEncounter(99, EVIL_OUTCOME_SOLO));

    // The capture penalty is floored at zero through the same award path.
    ResetStorySave();
    EXPECT(Renown_AwardEncounter(2, EVIL_OUTCOME_CAPTURE));
    EXPECT_EQ(Renown_Get(), 0);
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
