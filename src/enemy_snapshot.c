#include <stddef.h>

#include "global.h"
#include "battle.h"
#include "pokemon.h"
#include "dna_samples.h"
#include "enemy_snapshot.h"
#include "story_systems.h"
#include "constants/battle.h"
#include "constants/opponents.h"

// The snapshot has to fit inside the bytes that struct DnaSamplesSave kept as reserved
// storage; the containing struct owns the outer size assertion.
// The GBA APCS ABI aligns aggregates to 4 bytes; the identity hash fills that padding, so
// the party struct and the whole snapshot need no extra storage.
STATIC_ASSERT(sizeof(struct EnemySnapshotPartySave) == 28, EnemySnapshotPartySize);
STATIC_ASSERT(sizeof(struct EnemyBattleSnapshotSave) == ENEMY_SNAPSHOT_SIZE,
              EnemySnapshotSaveSize);
STATIC_ASSERT(PARTY_SIZE == ENEMY_SNAPSHOT_PARTY_SIZE, EnemySnapshotPartyCount);
STATIC_ASSERT(offsetof(struct EnemySnapshotPartySave, identityHash) == 0x1A,
              EnemySnapshotIdentityHashOffset);
STATIC_ASSERT(offsetof(struct EnemyBattleSnapshotSave, trainerId) == 0x38,
              EnemySnapshotTrainerOffset);
STATIC_ASSERT(offsetof(struct EnemyBattleSnapshotSave, encounterId) == 0x3C,
              EnemySnapshotEncounterOffset);
STATIC_ASSERT(offsetof(struct EnemyBattleSnapshotSave, valid) == 0x3D,
              EnemySnapshotValidOffset);
STATIC_ASSERT(offsetof(struct EnemyBattleSnapshotSave, identityCheck) == 0x3E,
              EnemySnapshotIdentityCheckOffset);

// Persistent status conditions only. Sleep turns are part of STATUS1_SLEEP, and the toxic
// counter is stored so a badly poisoned enemy resumes at the same stage.
#define ENEMY_SNAPSHOT_STATUS_MASK (STATUS1_ANY | STATUS1_TOXIC_COUNTER)

// Battle types whose parties are not ordinary story trainer parties. Their enemy state
// must never reach an evil-organization snapshot.
#define ENEMY_SNAPSHOT_EXCLUDED_BATTLES                                     \
    (BATTLE_TYPE_LINK | BATTLE_TYPE_RECORDED_LINK | BATTLE_TYPE_SAFARI      \
   | BATTLE_TYPE_FRONTIER | BATTLE_TYPE_EREADER_TRAINER                     \
   | BATTLE_TYPE_TRAINER_HILL | BATTLE_TYPE_CATCH_TUTORIAL)

// FNV-1a. A 16-bit fold is enough to reject a different species sequence: a party that was
// reordered or re-picked by a pool matches with probability 1/65536 per opponent.
#define ENEMY_SNAPSHOT_HASH_INIT  2166136261u
#define ENEMY_SNAPSHOT_HASH_PRIME 16777619u

static enum EnemySnapshotRestoreResult sLastRestoreResult = ENEMY_SNAPSHOT_RESTORE_NONE;

static struct EnemyBattleSnapshotSave *EnemySnapshot_Get(void)
{
    // The snapshot lives inside the DNA save struct, so its magic/version migration has to
    // run first; DnaSamples_EnsureInit only wipes the region when the magic is missing.
    DnaSamples_EnsureInit();
    return &gSaveBlock2Ptr->pokedex.dnaSamples.enemySnapshot;
}

static bool32 EnemySnapshot_IsPlayerDefeated(u32 battleOutcome)
{
    return battleOutcome == B_OUTCOME_LOST
        || battleOutcome == B_OUTCOME_DREW
        || battleOutcome == B_OUTCOME_FORFEITED;
}

static bool32 EnemySnapshot_IsEncounterResolved(u8 state)
{
    return state == EVIL_ENC_COMPLETED
        || state == EVIL_ENC_CAPTURED
        || state == EVIL_ENC_FAILED_LOCKED;
}

static u32 EnemySnapshot_HashByte(u32 hash, u8 value)
{
    return (hash ^ value) * ENEMY_SNAPSHOT_HASH_PRIME;
}

static u16 EnemySnapshot_FoldHash(u32 hash)
{
    return (u16)((hash >> 16) ^ (hash & 0xFFFF));
}

// Species identity of every generated slot, in order. The expansion stores one species
// constant per form, so a battle-start form change is reflected in this value. The hash is
// position-sensitive: moving a Pokémon to another slot changes the sequence.
static u16 EnemySnapshot_HashParty(enum BattleTrainer trainer, u8 count)
{
    u32 hash = ENEMY_SNAPSHOT_HASH_INIT;
    u8 i;

    if (count > ENEMY_SNAPSHOT_PARTY_SIZE)
        count = ENEMY_SNAPSHOT_PARTY_SIZE;

    for (i = 0; i < count; i++)
    {
        u16 species = GetMonData(&gParties[trainer][i], MON_DATA_SPECIES);

        hash = EnemySnapshot_HashByte(hash, species & 0xFF);
        hash = EnemySnapshot_HashByte(hash, species >> 8);
    }

    return EnemySnapshot_FoldHash(hash);
}

// Integrity check over the snapshot's own identity fields. It catches a partially written
// or stale region before any HP/status write.
static u16 EnemySnapshot_ComputeCheck(const struct EnemyBattleSnapshotSave *snapshot)
{
    u32 hash = ENEMY_SNAPSHOT_HASH_INIT;
    u8 slot;

    hash = EnemySnapshot_HashByte(hash, snapshot->encounterId);

    for (slot = 0; slot < ENEMY_SNAPSHOT_OPPONENTS; slot++)
    {
        const struct EnemySnapshotPartySave *party = &snapshot->party[slot];
        u16 trainerId = snapshot->trainerId[slot];

        hash = EnemySnapshot_HashByte(hash, trainerId & 0xFF);
        hash = EnemySnapshot_HashByte(hash, trainerId >> 8);
        hash = EnemySnapshot_HashByte(hash, party->partyCount);
        hash = EnemySnapshot_HashByte(hash, party->enteredMask);
        hash = EnemySnapshot_HashByte(hash, party->identityHash & 0xFF);
        hash = EnemySnapshot_HashByte(hash, party->identityHash >> 8);
    }

    return EnemySnapshot_FoldHash(hash);
}

static void EnemySnapshot_ClearParty(struct EnemySnapshotPartySave *party)
{
    memset(party, 0, sizeof(*party));
}

// Reads the enemy party of one trainer. The engine already tracks whether a party slot was
// ever sent out in gBattleStruct->partyState[]; that bitmask is what separates "damaged"
// from "never entered", which an HP comparison could not do (a fainted mon and a healthy
// one both differ from full HP, and an unentered mon is simply at full HP).
static void EnemySnapshot_CaptureParty(struct EnemySnapshotPartySave *dst,
                                       enum BattleTrainer trainer, u16 trainerId)
{
    u8 count;
    u8 i;

    EnemySnapshot_ClearParty(dst);

    if (trainerId == TRAINER_NONE)
        return;

    count = gPartiesCount[trainer];
    if (count > ENEMY_SNAPSHOT_PARTY_SIZE)
        count = ENEMY_SNAPSHOT_PARTY_SIZE;

    dst->partyCount = count;
    dst->identityHash = EnemySnapshot_HashParty(trainer, count);

    for (i = 0; i < count; i++)
    {
        struct Pokemon *mon = &gParties[trainer][i];

        if (!gBattleStruct->partyState[trainer][i].sentOut)
            continue;

        dst->enteredMask |= 1 << i;
        dst->hp[i] = GetMonData(mon, MON_DATA_HP);
        dst->status[i] = GetMonData(mon, MON_DATA_STATUS) & ENEMY_SNAPSHOT_STATUS_MASK;
    }
}

static u8 EnemySnapshot_CountAlive(const struct EnemyBattleSnapshotSave *snapshot)
{
    u8 alive = 0;
    u8 slot;
    u8 i;

    for (slot = 0; slot < ENEMY_SNAPSHOT_OPPONENTS; slot++)
    {
        const struct EnemySnapshotPartySave *party = &snapshot->party[slot];

        for (i = 0; i < party->partyCount && i < ENEMY_SNAPSHOT_PARTY_SIZE; i++)
        {
            if ((party->enteredMask & (1 << i)) && party->hp[i] != 0)
                alive++;
        }
    }

    return alive;
}

void EnemySnapshot_CaptureAfterBattle(u16 trainerA, u16 trainerB, u32 battleOutcome)
{
    struct EnemyBattleSnapshotSave *snapshot;
    u8 encounterId;
    bool32 capturedA;
    bool32 capturedB;

    if (!(gBattleTypeFlags & BATTLE_TYPE_TRAINER))
        return;
    if (HasAnyBattleFlags(ENEMY_SNAPSHOT_EXCLUDED_BATTLES))
        return;

    encounterId = StorySys_GetActiveEncounterId();

    // Fall back to the trainer ids if a battle was started without the begin special. The
    // encounter id, not the trainer, stays the identity that is saved.
    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        encounterId = StorySys_GetEncounterIdForTrainer(trainerA);
    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        encounterId = StorySys_GetEncounterIdForTrainer(trainerB);
    if (encounterId == EVIL_ENCOUNTER_ID_NONE)
        return;

    // Only record the battle if one of its trainers really belongs to that encounter. This
    // keeps an unrelated trainer battle from writing into (or clearing) the snapshot.
    capturedA = (StorySys_GetEncounterIdForTrainer(trainerA) == encounterId);
    capturedB = (StorySys_GetEncounterIdForTrainer(trainerB) == encounterId);

    if (!capturedA && !capturedB)
        return;

    // A finished encounter can never be retried, so it must not keep a usable snapshot.
    if (EnemySnapshot_IsEncounterResolved(EvilEncounter_GetState(encounterId)))
    {
        EnemySnapshot_ClearForEncounter(encounterId);
        return;
    }

    snapshot = EnemySnapshot_Get();

    if (!EnemySnapshot_IsPlayerDefeated(battleOutcome))
    {
        // Victory: the enemy was not left in a resumable state, so drop the pending retry
        // state for this encounter only.
        EnemySnapshot_ClearForEncounter(encounterId);
        return;
    }

    // One pending retry slot: keep a valid snapshot that belongs to a different,
    // still-unresolved encounter. That encounter's retry is more valuable than this loss,
    // and this encounter simply stays at full health when it is retried.
    if (snapshot->valid == ENEMY_SNAPSHOT_VALID_MAGIC
        && snapshot->encounterId != EVIL_ENCOUNTER_ID_NONE
        && snapshot->encounterId != encounterId
        && !EnemySnapshot_IsEncounterResolved(EvilEncounter_GetState(snapshot->encounterId)))
    {
        return;
    }

    memset(snapshot, 0, sizeof(*snapshot));
    snapshot->encounterId = encounterId;
    snapshot->trainerId[ENEMY_SNAPSHOT_SLOT_OPPONENT_A] = trainerA;
    snapshot->trainerId[ENEMY_SNAPSHOT_SLOT_OPPONENT_B] = trainerB;

    if (capturedA)
        EnemySnapshot_CaptureParty(&snapshot->party[ENEMY_SNAPSHOT_SLOT_OPPONENT_A],
                                   B_TRAINER_OPPONENT_A, trainerA);
    if (capturedB)
        EnemySnapshot_CaptureParty(&snapshot->party[ENEMY_SNAPSHOT_SLOT_OPPONENT_B],
                                   B_TRAINER_OPPONENT_B, trainerB);

    // A snapshot with no usable party (or with every enemy fainted) cannot be restored;
    // leave the region empty instead of marking it valid.
    if (EnemySnapshot_CountAlive(snapshot) == 0)
    {
        memset(snapshot, 0, sizeof(*snapshot));
        return;
    }

    snapshot->identityCheck = EnemySnapshot_ComputeCheck(snapshot);
    snapshot->valid = ENEMY_SNAPSHOT_VALID_MAGIC;
}

// TRUE when the freshly generated party is the same species sequence as the saved party.
// A count change is a mismatch too: the party that would receive the saved HP no longer
// has the same shape.
static bool32 EnemySnapshot_PartyIdentityMatches(const struct EnemySnapshotPartySave *saved,
                                                 enum BattleTrainer trainer)
{
    u8 count;

    if (saved->partyCount == 0)
        return TRUE; // Nothing saved for this slot; nothing to validate or write.

    if (saved->partyCount > ENEMY_SNAPSHOT_PARTY_SIZE)
        return FALSE;

    count = gPartiesCount[trainer];
    if (count > ENEMY_SNAPSHOT_PARTY_SIZE)
        count = ENEMY_SNAPSHOT_PARTY_SIZE;

    if (saved->partyCount != count)
        return FALSE;

    return EnemySnapshot_HashParty(trainer, count) == saved->identityHash;
}

// Writes saved HP/status into the freshly generated (and already level-scaled) enemy party.
// Only slots that actually entered battle are touched: an unentered slot keeps exactly what
// the trainer party generator and the scaling produced for this attempt. Identity has
// already been validated by the caller, and the count check stays as a safety net.
static void EnemySnapshot_RestoreParty(const struct EnemySnapshotPartySave *saved,
                                       enum BattleTrainer trainer)
{
    u8 count;
    u8 i;

    if (saved->partyCount == 0)
        return;

    count = gPartiesCount[trainer];
    if (count > ENEMY_SNAPSHOT_PARTY_SIZE)
        count = ENEMY_SNAPSHOT_PARTY_SIZE;

    if (saved->partyCount > count)
        return; // Regenerated party is smaller than the one that was saved: refuse.

    for (i = 0; i < saved->partyCount; i++)
    {
        struct Pokemon *mon = &gParties[trainer][i];
        u16 maxHp;
        u16 hp;
        u32 status;

        if (!(saved->enteredMask & (1 << i)))
            continue;

        maxHp = GetMonData(mon, MON_DATA_MAX_HP);
        hp = saved->hp[i];
        if (hp > maxHp)
            hp = maxHp;

        // A fainted mon keeps 0 HP and no status; a living one keeps the exact condition.
        status = (hp == 0) ? 0 : (saved->status[i] & ENEMY_SNAPSHOT_STATUS_MASK);

        SetMonData(mon, MON_DATA_HP, &hp);
        SetMonData(mon, MON_DATA_STATUS, &status);
    }
}

enum EnemySnapshotRestoreResult EnemySnapshot_TryRestore(u8 encounterId, u16 trainerA, u16 trainerB)
{
    struct EnemyBattleSnapshotSave *snapshot = EnemySnapshot_Get();
    const struct EnemySnapshotPartySave *partyA = &snapshot->party[ENEMY_SNAPSHOT_SLOT_OPPONENT_A];
    const struct EnemySnapshotPartySave *partyB = &snapshot->party[ENEMY_SNAPSHOT_SLOT_OPPONENT_B];
    enum EnemySnapshotRestoreResult result;

    if (snapshot->valid != ENEMY_SNAPSHOT_VALID_MAGIC
        || snapshot->encounterId == EVIL_ENCOUNTER_ID_NONE
        || encounterId == EVIL_ENCOUNTER_ID_NONE)
    {
        result = ENEMY_SNAPSHOT_RESTORE_NONE;
        goto done;
    }

    // Belongs to another encounter: leave it alone for its own retry. No data is applied.
    if (snapshot->encounterId != encounterId)
    {
        result = ENEMY_SNAPSHOT_RESTORE_NONE;
        goto done;
    }

    // A resolved encounter can never be retried, even if an older save still carries a
    // populated snapshot for it.
    if (EnemySnapshot_IsEncounterResolved(EvilEncounter_GetState(encounterId)))
    {
        EnemySnapshot_ClearForEncounter(encounterId);
        result = ENEMY_SNAPSHOT_RESTORE_MISMATCH;
        goto done;
    }

    if (snapshot->identityCheck != EnemySnapshot_ComputeCheck(snapshot))
    {
        result = ENEMY_SNAPSHOT_RESTORE_MISMATCH;
        goto done;
    }

    if (EnemySnapshot_CountAlive(snapshot) == 0)
    {
        EnemySnapshot_ClearForEncounter(encounterId);
        result = ENEMY_SNAPSHOT_RESTORE_MISMATCH;
        goto done;
    }

    // Trainer identity of each populated slot.
    if ((partyA->partyCount != 0 && snapshot->trainerId[ENEMY_SNAPSHOT_SLOT_OPPONENT_A] != trainerA)
        || (partyB->partyCount != 0 && snapshot->trainerId[ENEMY_SNAPSHOT_SLOT_OPPONENT_B] != trainerB))
    {
        result = ENEMY_SNAPSHOT_RESTORE_MISMATCH;
        goto done;
    }

    if (partyA->partyCount == 0 && partyB->partyCount == 0)
    {
        result = ENEMY_SNAPSHOT_RESTORE_MISMATCH;
        goto done;
    }

    // The enemy party must exist before its condition can be restored.
    if ((partyA->partyCount != 0 && gPartiesCount[B_TRAINER_OPPONENT_A] == 0)
        || (partyB->partyCount != 0 && gPartiesCount[B_TRAINER_OPPONENT_B] == 0))
    {
        result = ENEMY_SNAPSHOT_RESTORE_FAILED;
        goto done;
    }

    // Validate every populated slot before writing anything, so a mismatch can never leave
    // a half-restored battle.
    if (!EnemySnapshot_PartyIdentityMatches(partyA, B_TRAINER_OPPONENT_A)
        || !EnemySnapshot_PartyIdentityMatches(partyB, B_TRAINER_OPPONENT_B))
    {
        result = ENEMY_SNAPSHOT_RESTORE_MISMATCH;
        goto done;
    }

    EnemySnapshot_RestoreParty(partyA, B_TRAINER_OPPONENT_A);
    EnemySnapshot_RestoreParty(partyB, B_TRAINER_OPPONENT_B);
    result = ENEMY_SNAPSHOT_RESTORE_SUCCESS;

done:
    sLastRestoreResult = result;
    return result;
}

enum EnemySnapshotRestoreResult EnemySnapshot_GetLastRestoreResult(void)
{
    return sLastRestoreResult;
}

void EnemySnapshot_ClearAll(void)
{
    memset(EnemySnapshot_Get(), 0, sizeof(struct EnemyBattleSnapshotSave));
}

void EnemySnapshot_ClearForEncounter(u8 encounterId)
{
    struct EnemyBattleSnapshotSave *snapshot = EnemySnapshot_Get();

    if (snapshot->valid != ENEMY_SNAPSHOT_VALID_MAGIC)
        return;
    if (encounterId == EVIL_ENCOUNTER_ID_NONE || snapshot->encounterId != encounterId)
        return;

    memset(snapshot, 0, sizeof(*snapshot));
}

void EnemySnapshot_ClearIfResolvedOtherEncounter(u8 keepEncounterId)
{
    struct EnemyBattleSnapshotSave *snapshot = EnemySnapshot_Get();

    if (snapshot->valid != ENEMY_SNAPSHOT_VALID_MAGIC)
        return;
    if (snapshot->encounterId == keepEncounterId)
        return;

    // A valid pending retry for another unfinished encounter must survive the start of an
    // unrelated battle. Only a snapshot whose encounter is already resolved is dropped.
    if (!EnemySnapshot_IsEncounterResolved(EvilEncounter_GetState(snapshot->encounterId)))
        return;

    memset(snapshot, 0, sizeof(*snapshot));
}

bool32 EnemySnapshot_IsValidFor(u8 encounterId)
{
    struct EnemyBattleSnapshotSave *snapshot = EnemySnapshot_Get();

    return snapshot->valid == ENEMY_SNAPSHOT_VALID_MAGIC
        && encounterId != EVIL_ENCOUNTER_ID_NONE
        && snapshot->encounterId == encounterId;
}

u16 EnemySnapshot_DebugValidate(void)
{
    const struct EnemyBattleSnapshotSave *snapshot = EnemySnapshot_Get();
    u16 problems = 0;
    u8 slot;

    if (snapshot->valid == 0)
        return 0;

    if (snapshot->valid != ENEMY_SNAPSHOT_VALID_MAGIC)
        return 1;

    if (snapshot->encounterId == EVIL_ENCOUNTER_ID_NONE || snapshot->encounterId >= STORY_ENC_MAX)
        problems++;

    if (snapshot->identityCheck != EnemySnapshot_ComputeCheck(snapshot))
        problems++;

    for (slot = 0; slot < ENEMY_SNAPSHOT_OPPONENTS; slot++)
    {
        const struct EnemySnapshotPartySave *party = &snapshot->party[slot];
        u8 i;

        if (party->partyCount == 0)
            continue;

        if (party->partyCount > ENEMY_SNAPSHOT_PARTY_SIZE)
            problems++;
        if (party->enteredMask & ~((1 << ENEMY_SNAPSHOT_PARTY_SIZE) - 1))
            problems++;
        if (snapshot->trainerId[slot] == TRAINER_NONE)
            problems++;

        for (i = 0; i < ENEMY_SNAPSHOT_PARTY_SIZE; i++)
        {
            if (i >= party->partyCount && (party->enteredMask & (1 << i)))
                problems++;
        }
    }

    if (EnemySnapshot_CountAlive(snapshot) == 0)
        problems++;

    return problems;
}
