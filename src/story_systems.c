#include "global.h"
#include "pokemon.h"
#include "story_systems.h"
#include "dna_samples.h"
#include "event_data.h"
#include "enemy_snapshot.h"
#include "special_encounters.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/vars.h"

#include "data/story_encounters.h"

// The struct must occupy the whole 52-byte filler it replaced, otherwise every field
// after it in SaveBlock1 would shift and break existing saves.
STATIC_ASSERT(sizeof(struct StorySystemsSave) == 52, StorySystemsSaveSize);
// SaveBreak guard: the 52-byte story block sits in the former SaveBlock1 seen-flag filler,
// so that filler must never be freed (it would move the block and break saves).
STATIC_ASSERT(FREE_EXTRA_SEEN_FLAGS_SAVEBLOCK1 == FALSE, StorySystemsSaveBlock1FillerUsed);
STATIC_ASSERT(STORY_FRIENDSHIP_HOSTILE_MAX < STORY_FRIENDSHIP_UNFRIENDLY_MAX, StorySystemsBandOrder1);
STATIC_ASSERT(STORY_FRIENDSHIP_UNFRIENDLY_MAX < STORY_FRIENDSHIP_NEUTRAL_MAX, StorySystemsBandOrder2);
STATIC_ASSERT(STORY_FRIENDSHIP_NEUTRAL_MAX < STORY_FRIENDSHIP_FRIENDLY_MAX, StorySystemsBandOrder3);
STATIC_ASSERT(STORY_FRIENDSHIP_FRIENDLY_MAX < STORY_FRIENDSHIP_MAX, StorySystemsBandOrder4);

#define STORY_SAVE (gSaveBlock1Ptr->story)

// Lowest friendship value in each band, derived from the config thresholds.
static const u8 sFriendshipBandMin[FRIENDSHIP_BAND_COUNT] =
{
    0,
    STORY_FRIENDSHIP_HOSTILE_MAX + 1,
    STORY_FRIENDSHIP_UNFRIENDLY_MAX + 1,
    STORY_FRIENDSHIP_NEUTRAL_MAX + 1,
    STORY_FRIENDSHIP_FRIENDLY_MAX + 1,
};

// Renown paid per rank and outcome (solo win / rival-assisted win / captured).
static const s16 sRenownTable[EVIL_RANK_COUNT][EVIL_OUTCOME_COUNT] =
{
    { STORY_RENOWN_GRUNT_SOLO,     STORY_RENOWN_GRUNT_ASSISTED,     STORY_RENOWN_GRUNT_CAPTURE },
    { STORY_RENOWN_ADMIN_SOLO,     STORY_RENOWN_ADMIN_ASSISTED,     STORY_RENOWN_ADMIN_CAPTURE },
    { STORY_RENOWN_COMMANDER_SOLO, STORY_RENOWN_COMMANDER_ASSISTED, STORY_RENOWN_COMMANDER_CAPTURE },
    { STORY_RENOWN_LEADER_SOLO,    STORY_RENOWN_LEADER_ASSISTED,    STORY_RENOWN_LEADER_CAPTURE },
    { STORY_RENOWN_BOSS_SOLO,      STORY_RENOWN_BOSS_ASSISTED,      STORY_RENOWN_BOSS_CAPTURE },
};

static bool32 sStorySystemsChecked;

static bool32 StorySystems_IsBlank(void)
{
    const u8 *bytes = (const u8 *)&STORY_SAVE;
    u32 i;

    for (i = 0; i < sizeof(struct StorySystemsSave); i++)
    {
        if (bytes[i] != 0)
            return FALSE;
    }

    return TRUE;
}

static void StorySystems_SetDefaults(void)
{
    u32 i;

    for (i = 0; i < STORY_CHAR_COUNT; i++)
        STORY_SAVE.friendship[i] = STORY_FRIENDSHIP_DEFAULT;
}

// Saves created before this system existed have zeroed filler where the struct now
// lives; adopt defaults instead of starting every character at 0 (Hostile). Runs once
// per session, not on every getter call.
static void StorySystems_EnsureInit(void)
{
    if (sStorySystemsChecked)
        return;

    sStorySystemsChecked = TRUE;

    if (StorySystems_IsBlank())
        StorySystems_SetDefaults();
}

void StorySystems_Init(void)
{
    sStorySystemsChecked = TRUE;
    StorySystems_SetDefaults();
}

// The guard above caches the result for one save, not for one emulator session. A save
// loaded after another save (Continue, link exit) must run the blank check again, or a
// pre-system save keeps friendship 0 (Hostile) for the rest of the session.
void StorySystems_OnSaveLoad(void)
{
    sStorySystemsChecked = FALSE;
}

static bool32 StorySystems_IsValidCharacter(u16 character)
{
    return character < STORY_CHAR_COUNT;
}

// One-shot keys must be permanent saved flags. Temporary flags are cleared on every
// map load and daily flags reset each day, so either would let a scene pay out again;
// flag 0 is rejected by GetFlagPointer and ids past the array would corrupt memory.
static bool32 StorySystems_IsValidGuardFlag(u16 flagId)
{
    return flagId > TEMP_FLAGS_END && flagId < DAILY_FLAGS_START;
}

static void StorySystems_SetFriendship(u8 character, u16 value)
{
    if (value > STORY_FRIENDSHIP_MAX)
        value = STORY_FRIENDSHIP_MAX;

    STORY_SAVE.friendship[character] = value;
}

u8 Friendship_Get(u8 character)
{
    StorySystems_EnsureInit();

    if (!StorySystems_IsValidCharacter(character))
        return 0;

    if (STORY_SAVE.friendship[character] > STORY_FRIENDSHIP_MAX)
        return STORY_FRIENDSHIP_MAX;

    return STORY_SAVE.friendship[character];
}

u8 Friendship_GetBand(u8 character)
{
    u8 band;

    if (!StorySystems_IsValidCharacter(character))
        return FRIENDSHIP_BAND_INVALID;

    for (band = FRIENDSHIP_BAND_COUNT - 1; band > 0; band--)
    {
        if (Friendship_Get(character) >= sFriendshipBandMin[band])
            return band;
    }

    return FRIENDSHIP_BAND_HOSTILE;
}

bool32 Friendship_AddOnce(u8 character, s16 delta, u16 flagId)
{
    s32 value;

    if (!StorySystems_IsValidCharacter(character))
        return FALSE;
    if (!StorySystems_IsValidGuardFlag(flagId))
        return FALSE;
    if (FlagGet(flagId))
        return FALSE;

    value = (s32)Friendship_Get(character) + delta;

    if (value < 0)
        value = 0;
    if (value > STORY_FRIENDSHIP_MAX)
        value = STORY_FRIENDSHIP_MAX;

    StorySystems_SetFriendship(character, (u16)value);
    FlagSet(flagId);

    return TRUE;
}

// --- Renown storage ----------------------------------------------------------
// One unsigned 24-bit value split over two save blocks so neither block grows and no
// field moves: the low 16 bits in struct StorySystemsSave.renown and the high 8 bits in
// struct DnaSamplesSave.reserved[0]. Every read and write goes through the functions
// below. Nothing else may touch either half.
//
// The high byte may only be used after DnaSamples_EnsureInit(): it wipes the DNA block
// only when the magic is missing. An old save therefore gets a zero high byte and a
// reinitialized collection, while a valid save keeps its collection and its high byte.
// The call is idempotent, so repeated initialization cannot reset either value.
static u8 *Renown_GetHighByte(void)
{
    DnaSamples_EnsureInit();
    return &gSaveBlock2Ptr->pokedex.dnaSamples.reserved[0];
}

u32 Renown_Get(void)
{
    StorySystems_EnsureInit();
    return (u32)STORY_SAVE.renown | ((u32)*Renown_GetHighByte() << 16);
}

void Renown_Set(u32 value)
{
    u8 *high;

    if (value > STORY_RENOWN_MAX)
        value = STORY_RENOWN_MAX;

    StorySystems_EnsureInit();
    high = Renown_GetHighByte();

    STORY_SAVE.renown = value & 0xFFFF;
    *high = (value >> 16) & 0xFF;
}

void Renown_Add(s32 delta)
{
    s32 value = (s32)Renown_Get() + delta;

    if (value < 0)
        value = 0;
    if ((u32)value > STORY_RENOWN_MAX)
        value = STORY_RENOWN_MAX;

    Renown_Set(value);
}

bool32 Renown_AddOnce(s16 delta, u16 flagId)
{
    if (!StorySystems_IsValidGuardFlag(flagId))
        return FALSE;
    if (FlagGet(flagId))
        return FALSE;

    Renown_Add(delta);
    FlagSet(flagId);

    return TRUE;
}

// --- Evil-organization encounter scaling ------------------------------------

const struct EvilEncounterDef *EvilEncounter_GetDef(u16 trainerId)
{
    u32 i;

    if (trainerId == TRAINER_NONE)
        return NULL;

    for (i = 0; i < ARRAY_COUNT(sEvilEncounters); i++)
    {
        if (sEvilEncounters[i].trainerId == trainerId)
            return &sEvilEncounters[i];
    }

    return NULL;
}

const struct EvilEncounterDef *EvilEncounter_GetDefById(u8 encounterId)
{
    u32 i;

    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        return NULL;

    for (i = 0; i < ARRAY_COUNT(sEvilEncounters); i++)
    {
        if (sEvilEncounters[i].encounterId == encounterId)
            return &sEvilEncounters[i];
    }

    return NULL;
}

// --- Encounter state machine -------------------------------------------------
// Three bits per encounter, packed little-endian across encounterState[]. A value
// straddles a byte boundary when the shift is above 5.

u8 EvilEncounter_GetState(u8 encounterId)
{
    u32 bit, byte;
    u16 value;

    if (encounterId == EVIL_ENCOUNTER_ID_NONE || encounterId >= STORY_ENC_MAX)
        return EVIL_ENC_NOT_STARTED;

    bit = (u32)encounterId * 3;
    byte = bit >> 3;
    value = STORY_SAVE.encounterState[byte];
    if ((bit & 7) > 5)
        value |= (u16)STORY_SAVE.encounterState[byte + 1] << 8;

    return (value >> (bit & 7)) & 7;
}

void EvilEncounter_SetState(u8 encounterId, u8 state)
{
    u32 bit, byte, shift;
    u16 value;

    if (encounterId == EVIL_ENCOUNTER_ID_NONE || encounterId >= STORY_ENC_MAX)
        return;

    state &= 7;
    bit = (u32)encounterId * 3;
    byte = bit >> 3;
    shift = bit & 7;

    value = STORY_SAVE.encounterState[byte];
    if (shift > 5)
        value |= (u16)STORY_SAVE.encounterState[byte + 1] << 8;

    value = (value & ~(7 << shift)) | (state << shift);

    STORY_SAVE.encounterState[byte] = value & 0xFF;
    if (shift > 5)
        STORY_SAVE.encounterState[byte + 1] = value >> 8;

    // A completed, captured or permanently locked encounter can never be retried, so it
    // must not leave a restorable enemy snapshot behind.
    if (state == EVIL_ENC_COMPLETED
        || state == EVIL_ENC_CAPTURED
        || state == EVIL_ENC_FAILED_LOCKED)
        EnemySnapshot_ClearForEncounter(encounterId);
}

static bool32 EvilEncounter_IsRewardPaid(u8 encounterId)
{
    if (encounterId == EVIL_ENCOUNTER_ID_NONE || encounterId >= STORY_ENC_MAX)
        return FALSE;

    return (STORY_SAVE.encounterRewardBits[encounterId >> 3] >> (encounterId & 7)) & 1;
}

static void EvilEncounter_SetRewardPaid(u8 encounterId)
{
    if (encounterId == EVIL_ENCOUNTER_ID_NONE || encounterId >= STORY_ENC_MAX)
        return;

    STORY_SAVE.encounterRewardBits[encounterId >> 3] |= 1 << (encounterId & 7);
}

bool32 Renown_AwardEncounter(u8 encounterId, u8 outcome)
{
    const struct EvilEncounterDef *encounter = EvilEncounter_GetDefById(encounterId);

    if (encounter == NULL || encounter->rank >= EVIL_RANK_COUNT)
        return FALSE;
    if (outcome >= EVIL_OUTCOME_COUNT)
        return FALSE;
    if (EvilEncounter_IsRewardPaid(encounterId))
        return FALSE;

    Renown_Add(sRenownTable[encounter->rank][outcome]); // All clamping lives in Renown_Add
    EvilEncounter_SetRewardPaid(encounterId);

    return TRUE;
}

// States that must never be re-entered or rewarded again.
static bool32 EvilEncounter_IsResolved(u8 state)
{
    return state == EVIL_ENC_COMPLETED
        || state == EVIL_ENC_CAPTURED
        || state == EVIL_ENC_FAILED_LOCKED;
}

// Encounter id a trainer belongs to, or EVIL_ENCOUNTER_ID_NONE.
static u8 StorySystems_ResolveEncounterId(u16 trainerId)
{
    const struct EvilEncounterDef *encounter = EvilEncounter_GetDef(trainerId);

    if (encounter == NULL)
        return EVIL_ENCOUNTER_ID_NONE;

    // Reject a table row whose encounter id has no row of its own.
    if (EvilEncounter_GetDefById(encounter->encounterId) == NULL)
        return EVIL_ENCOUNTER_ID_NONE;

    return encounter->encounterId;
}

// Encounter id of the active encounter, or EVIL_ENCOUNTER_ID_NONE.
static u8 StorySystems_GetActiveEncounterId(void)
{
    if (STORY_SAVE.activeEncounterId == EVIL_ENCOUNTER_ID_NONE)
        return EVIL_ENCOUNTER_ID_NONE;

    if (EvilEncounter_GetDefById(STORY_SAVE.activeEncounterId) == NULL)
        return EVIL_ENCOUNTER_ID_NONE;

    return STORY_SAVE.activeEncounterId;
}

u8 StorySys_GetActiveEncounterId(void)
{
    return StorySystems_GetActiveEncounterId();
}

u8 StorySys_GetEncounterIdForTrainer(u16 trainerId)
{
    return StorySystems_ResolveEncounterId(trainerId);
}

u8 EvilEncounter_GetHighestPartyLevel(void)
{
    u8 highest = 1; // Sane minimum if the party is empty.
    u32 i;

    // gPlayerParty is the live battle party (gParties[B_TRAINER_PLAYER]); the copy in
    // SaveBlock1 is only synced when the game saves, so reading it here would scale the
    // encounter from the party as it was at the last save.
    for (i = 0; i < gPartiesCount[B_TRAINER_PLAYER] && i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        u8 level;

        if (!GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
            continue;
        if (GetMonData(mon, MON_DATA_SANITY_IS_EGG))
            continue;

        level = GetMonData(mon, MON_DATA_LEVEL);
        if (level > highest)
            highest = level;
    }

    return highest;
}

u8 EvilEncounter_CalculateLevel(u8 rank, u8 highestPartyLevel, bool32 hasSixthBadge)
{
    s16 level;

    if (!hasSixthBadge)
        level = (s16)highestPartyLevel + STORY_LEVEL_BONUS_BEFORE_BADGE6;
    else if (rank == EVIL_RANK_GRUNT)
        level = (s16)highestPartyLevel - STORY_LEVEL_PENALTY_GRUNT;
    else
        level = (s16)highestPartyLevel - STORY_LEVEL_PENALTY_OTHER;

    if (level < 1)
        level = 1;
    if (level > MAX_LEVEL)
        level = MAX_LEVEL;

    return level;
}

static void EvilEncounter_ScaleParty(struct Pokemon *party, u8 level)
{
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &party[i];
        enum Species species;
        u32 exp;
        u16 maxHp;

        if (!GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
            continue;

        // CalculateMonStats derives the level from experience and writes it back, so
        // setting MON_DATA_LEVEL alone would be undone. Set the experience for the target
        // level first, then recalculate every stat from it.
        species = GetMonData(mon, MON_DATA_SPECIES);
        exp = gExperienceTables[gSpeciesInfo[species].growthRate][level];
        SetMonData(mon, MON_DATA_EXP, &exp);
        SetMonData(mon, MON_DATA_LEVEL, &level);
        CalculateMonStats(mon);

        // A freshly created opponent always starts at full HP, but scaling changed its
        // max HP. Phase 5 replaces this with the saved snapshot.
        maxHp = GetMonData(mon, MON_DATA_MAX_HP);
        SetMonData(mon, MON_DATA_HP, &maxHp);
    }
}

void EvilEncounter_ScaleOpponentParties(u16 trainerA, u16 trainerB, bool32 opponentBCreated)
{
    const struct EvilEncounterDef *encounterA = EvilEncounter_GetDef(trainerA);
    const struct EvilEncounterDef *encounterB = NULL;
    u8 highestPartyLevel;
    bool32 hasSixthBadge;

    if (opponentBCreated)
        encounterB = EvilEncounter_GetDef(trainerB);

    if (encounterA == NULL && encounterB == NULL)
        return;

    highestPartyLevel = EvilEncounter_GetHighestPartyLevel();
    hasSixthBadge = FlagGet(FLAG_BADGE06_GET);

    // Each slot is scaled only when its own trainer is designated. An unrelated AI partner
    // placed in opponent B keeps its authored levels.
    if (encounterA != NULL && encounterA->rank < EVIL_RANK_COUNT)
        EvilEncounter_ScaleParty(&gParties[B_TRAINER_OPPONENT_A][0],
                                 EvilEncounter_CalculateLevel(encounterA->rank, highestPartyLevel, hasSixthBadge));

    if (encounterB != NULL && encounterB->rank < EVIL_RANK_COUNT)
        EvilEncounter_ScaleParty(&gParties[B_TRAINER_OPPONENT_B][0],
                                 EvilEncounter_CalculateLevel(encounterB->rank, highestPartyLevel, hasSixthBadge));
}

// --- Script specials --------------------------------------------------------

// One battle is one story encounter: if either opponent belongs to a designated row, that
// row's encounter id becomes the battle-scoped active encounter. Two designated opponents
// that must share an encounter use the same encounter id in src/data/story_encounters.h.
static u16 StorySystems_BeginEncounterFor(u16 trainerA, u16 trainerB)
{
    u8 encounterId = StorySystems_ResolveEncounterId(trainerA);

    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        encounterId = StorySystems_ResolveEncounterId(trainerB);

    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        return EVIL_ENCOUNTER_RESULT_INVALID;

    // A finished encounter can never be re-entered; retries of an in-progress encounter
    // (for example after a solo loss) are allowed.
    if (EvilEncounter_IsResolved(EvilEncounter_GetState(encounterId)))
        return EVIL_ENCOUNTER_RESULT_BLOCKED;

    // A genuinely new encounter must not inherit another encounter's enemy state, but a
    // valid pending retry for an unfinished encounter is kept: identity validation stops
    // any cross-encounter restore anyway. Only a snapshot for an already-resolved
    // encounter is dropped.
    if (EvilEncounter_GetState(encounterId) == EVIL_ENC_NOT_STARTED)
        EnemySnapshot_ClearIfResolvedOtherEncounter(encounterId);

    STORY_SAVE.activeEncounterId = encounterId;

    // Script mirror for branching; the save struct stays authoritative for C.
#if !IS_FRLG
    VarSet(VAR_STORY_ACTIVE_ENCOUNTER, encounterId);
#endif

    return encounterId;
}

void StorySys_BeginEncounter(void)
{
    gSpecialVar_Result = StorySystems_BeginEncounterFor(gSpecialVar_0x8004, TRAINER_NONE);
}

void StorySys_BeginEncounterForDouble(void)
{
    gSpecialVar_Result = StorySystems_BeginEncounterFor(gSpecialVar_0x8004, gSpecialVar_0x8005);
}

void StorySys_ClearActiveEncounter(void)
{
    STORY_SAVE.activeEncounterId = EVIL_ENCOUNTER_ID_NONE;

#if !IS_FRLG
    VarSet(VAR_STORY_ACTIVE_ENCOUNTER, EVIL_ENCOUNTER_ID_NONE);
#endif
}

void StorySys_HandleBattleLoss(u16 trainerA, u16 trainerB)
{
    u8 encounterId = StorySystems_GetActiveEncounterId();

    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        return;

    // Drop an id pointing at an already finished encounter, and clear the active encounter
    // when this battle was it. An unrelated battle leaves an overworld encounter intact.
    if (EvilEncounter_IsResolved(EvilEncounter_GetState(encounterId))
        || encounterId == StorySystems_ResolveEncounterId(trainerA)
        || encounterId == StorySystems_ResolveEncounterId(trainerB))
        StorySys_ClearActiveEncounter();
}

void StorySys_EndEncounter(void)
{
    u8 encounterId = StorySystems_GetActiveEncounterId();

    gSpecialVar_Result = (encounterId != EVIL_ENCOUNTER_ID_NONE)
                       ? encounterId
                       : EVIL_ENCOUNTER_ID_NONE;

    StorySys_ClearActiveEncounter();
}

void StorySys_EnableRivalHelp(void)
{
    u8 encounterId = StorySystems_GetActiveEncounterId();

    // Validate internally instead of trusting the script: an active, unfinished encounter
    // and a friendly-or-better rival are both required.
    if (encounterId == EVIL_ENCOUNTER_ID_NONE
        || EvilEncounter_IsResolved(EvilEncounter_GetState(encounterId))
        || Friendship_GetBand(STORY_CHAR_RIVAL) < FRIENDSHIP_BAND_FRIENDLY)
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    FlagSet(B_FLAG_NO_WHITEOUT);
    gSpecialVar_Result = TRUE;
}

// Both loss branches need the battle to return to the script: the friendly branch for the
// rival assist, the unfriendly branch for the capture scene. Unlike EnableRivalHelp this
// checks no friendship band, only that a live encounter is active.
void StorySys_EnableLossScene(void)
{
    u8 encounterId = StorySystems_GetActiveEncounterId();

    if (encounterId == EVIL_ENCOUNTER_ID_NONE
        || EvilEncounter_IsResolved(EvilEncounter_GetState(encounterId)))
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    FlagSet(B_FLAG_NO_WHITEOUT);
    gSpecialVar_Result = TRUE;
}

void StorySys_EncounterLost(void)
{
    u8 encounterId = StorySystems_GetActiveEncounterId();

    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    // Never downgrade a finished encounter back to "lost".
    if (EvilEncounter_IsResolved(EvilEncounter_GetState(encounterId)))
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    EvilEncounter_SetState(encounterId, EVIL_ENC_SOLO_LOST);

    // The loss scene runs without a whiteout; later battles must behave normally. The
    // encounter id is dropped too: the recorded state is the only thing a retry needs, and
    // leaving the id active would let an unrelated later battle act on this encounter.
    FlagClear(B_FLAG_NO_WHITEOUT);
    StorySys_ClearActiveEncounter();

    gSpecialVar_Result = TRUE;
}

void StorySys_CompleteEncounter(void)
{
    u8 encounterId = StorySystems_GetActiveEncounterId();
    u16 outcome = gSpecialVar_0x8004;
    u8 state;

    if (encounterId == EVIL_ENCOUNTER_ID_NONE || outcome >= EVIL_OUTCOME_COUNT)
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    state = EvilEncounter_GetState(encounterId);

    // A completed, captured or locked encounter can never be completed again, which also
    // makes a re-triggered script or battle callback harmless.
    if (EvilEncounter_IsResolved(state))
    {
        EnemySnapshot_ClearForEncounter(encounterId);
        FlagClear(B_FLAG_NO_WHITEOUT);
        StorySys_ClearActiveEncounter();
        gSpecialVar_Result = FALSE;
        return;
    }

    Renown_AwardEncounter(encounterId, outcome); // No-op if already paid
    EvilEncounter_SetState(encounterId, EVIL_ENC_COMPLETED);
    FlagClear(B_FLAG_NO_WHITEOUT);
    StorySys_ClearActiveEncounter();

    gSpecialVar_Result = TRUE;
}

void StorySys_GetEncounterState(void)
{
    u16 encounterId = gSpecialVar_0x8004;

    if (encounterId >= STORY_ENC_MAX)
    {
        gSpecialVar_Result = 0xFFFF;
        return;
    }

    gSpecialVar_Result = EvilEncounter_GetState(encounterId);
}

void StorySys_GetFriendship(void)
{
    u16 character = gSpecialVar_0x8004;

    gSpecialVar_Result = StorySystems_IsValidCharacter(character)
                       ? Friendship_Get(character)
                       : 0xFFFF;
}

void StorySys_GetFriendshipBand(void)
{
    u16 character = gSpecialVar_0x8004;
    u8 band;

    if (!StorySystems_IsValidCharacter(character))
    {
        gSpecialVar_Result = 0xFFFF;
        return;
    }

    band = Friendship_GetBand(character);

    gSpecialVar_Result = (band == FRIENDSHIP_BAND_INVALID) ? 0xFFFF : band;
}

void StorySys_AddFriendshipOnce(void)
{
    u16 character = gSpecialVar_0x8004;
    s16 delta = (s16)gSpecialVar_0x8005;
    u16 flagId = gSpecialVar_0x8006;

    // Validate before narrowing to u8, otherwise an id above 0xFF would alias a real
    // character.
    if (!StorySystems_IsValidCharacter(character))
    {
        gSpecialVar_Result = FALSE;
        return;
    }

    gSpecialVar_Result = Friendship_AddOnce(character, delta, flagId) ? TRUE : FALSE;
}

// The script variables are 16 bits, so the value is exposed in two parts instead of
// being truncated. Low 16 bits here, bits 16..23 in StorySys_GetRenownHigh.
void StorySys_GetRenown(void)
{
    gSpecialVar_Result = Renown_Get() & 0xFFFF;
}

void StorySys_GetRenownHigh(void)
{
    gSpecialVar_Result = Renown_Get() >> 16;
}

void StorySys_AddRenownOnce(void)
{
    s16 delta = (s16)gSpecialVar_0x8004;
    u16 flagId = gSpecialVar_0x8005;

    gSpecialVar_Result = Renown_AddOnce(delta, flagId) ? TRUE : FALSE;
}

void StorySys_Debug_SetRenown(void)
{
    u32 value = ((u32)(gSpecialVar_0x8005 & 0xFF) << 16) | gSpecialVar_0x8004;

    Renown_Set(value);
    gSpecialVar_Result = Renown_Get() & 0xFFFF;
}

// --- Debug/verification specials --------------------------------------------

void StorySys_Debug_SetFriendship(void)
{
    u16 character = gSpecialVar_0x8004;

    if (!StorySystems_IsValidCharacter(character))
    {
        gSpecialVar_Result = 0xFFFF;
        return;
    }

    StorySystems_SetFriendship(character, gSpecialVar_0x8005);
    gSpecialVar_Result = Friendship_Get(character);
}

void StorySys_Debug_ValidateDnaSamples(void)
{
    gSpecialVar_Result = DnaSamples_DebugValidate();
}

void StorySys_Debug_ValidateEnemySnapshot(void)
{
    gSpecialVar_Result = EnemySnapshot_DebugValidate();
}

void StorySys_Debug_ResetEncounter(void)
{
    u16 encounterId = gSpecialVar_0x8004;

    if (EvilEncounter_GetDefById(encounterId) == NULL)
    {
        gSpecialVar_Result = 0xFFFF;
        return;
    }

    EvilEncounter_SetState(encounterId, EVIL_ENC_NOT_STARTED);
    STORY_SAVE.encounterRewardBits[encounterId >> 3] &= ~(1 << (encounterId & 7));
    EnemySnapshot_ClearForEncounter(encounterId);

    gSpecialVar_Result = EvilEncounter_GetState(encounterId);
}

// Debug only: species in VAR_0x8004. Result is 0 when the species is not in the roster,
// 1 when it is in the roster but not discovered, 2 when it is discovered.
void StorySys_Debug_GetDiscovery(void)
{
    s16 index = DnaSamples_GetIndex(gSpecialVar_0x8004);

    if (index < 0)
    {
        gSpecialVar_Result = 0;
        return;
    }

    gSpecialVar_Result = DnaSamples_IsDiscovered((u8)index) ? 2 : 1;
}

// Debug only: registers a discovery without a battle, so the reward and the saved bit can
// be checked from a script. Species in VAR_0x8004; result is DNA_DISCOVERY_RESULT_*.
void StorySys_Debug_RegisterDiscovery(void)
{
    gSpecialVar_Result = DnaSamples_RegisterDiscovery(gSpecialVar_0x8004);
}

// Debug only: arms the next suitable wild encounter with the species in VAR_0x8004. The
// encounter is created by the normal wild encounter path, so the level rule, the capture
// prevention and the one-time discovery reward are the same as a natural encounter.
void StorySys_Debug_ForceSpecialEncounter(void)
{
    gSpecialVar_Result = SpecialEncounters_Debug_ForceSpecies(gSpecialVar_0x8004) ? 1 : 0;
}

void StorySys_Debug_GetScaledLevel(void)
{
    u16 rank = gSpecialVar_0x8004;
    u16 highest = gSpecialVar_0x8005;

    if (rank >= EVIL_RANK_COUNT)
    {
        gSpecialVar_Result = 0xFFFF;
        return;
    }

    gSpecialVar_Result = EvilEncounter_CalculateLevel(rank, highest, FlagGet(FLAG_BADGE06_GET));
}
