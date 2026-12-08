#ifndef GUARD_ENEMY_SNAPSHOT_H
#define GUARD_ENEMY_SNAPSHOT_H

#include "gba/types.h"
#include "constants/enemy_snapshot.h"

// Persistent enemy battle state for one designated encounter.
//
// Stored inside struct DnaSamplesSave (SaveBlock2), in the bytes that used to be its
// reserved area, so no save block grows and no field moves.
//
// HP is stored as an absolute value, not a percentage: the enemy party is regenerated and
// level-scaled for every attempt, and a percentage would round a 1 HP survivor down to 0
// (a wrong faint) and would silently heal or damage the enemy whenever the scaling target
// changes. Absolute HP restores the exact condition; it is clamped to the regenerated
// max HP on restore.
//
// status holds the persistent STATUS1 bits only (STATUS1_ANY plus the toxic counter);
// volatile battle state (confusion, flinch, stat stages, PP, ...) is deliberately not
// saved.
struct EnemySnapshotPartySave
{
    u16 hp[ENEMY_SNAPSHOT_PARTY_SIZE];      // 12  remaining HP, absolute; 0 = fainted
    u16 status[ENEMY_SNAPSHOT_PARTY_SIZE];  // 12  STATUS1 bits at the end of the battle
    u8 enteredMask;                          //  1  bit per party slot that was sent out
    u8 partyCount;                           //  1  party slots generated for this trainer
}; // 26 data bytes; 28 with the GBA ABI's 4-byte aggregate rounding

struct EnemyBattleSnapshotSave
{
    struct EnemySnapshotPartySave party[ENEMY_SNAPSHOT_OPPONENTS]; // 56
    u16 trainerId[ENEMY_SNAPSHOT_OPPONENTS];                       //  4  TRAINER_* that owns each slot
    u8 encounterId;                                                //  1  EVIL_ENCOUNTER_ID_NONE when empty
    u8 valid;                                                      //  1  ENEMY_SNAPSHOT_VALID_MAGIC
}; // 58 data bytes, 64 with aggregate rounding (ENEMY_SNAPSHOT_SIZE)

// Captures the enemy side at the end of a battle, before the engine zeroes the enemy
// parties. Only trainer battles that belong to a designated, unfinished encounter are
// recorded. A win clears a snapshot for that same encounter instead of storing one.
void EnemySnapshot_CaptureAfterBattle(u16 trainerA, u16 trainerB, u32 battleOutcome);

// Applies a snapshot to the opponent parties that DoTrainerBattle just generated and
// level-scaled. Returns TRUE only when a valid snapshot for this encounter and these
// trainers was applied. Unentered party slots are left untouched.
bool32 EnemySnapshot_TryRestore(u8 encounterId, u16 trainerA, u16 trainerB);

// Clears the snapshot when it belongs to encounterId. Used when an encounter is resolved.
void EnemySnapshot_ClearForEncounter(u8 encounterId);
// Clears the snapshot unless it belongs to keepEncounterId, so starting an unrelated
// encounter cannot inherit an older one's enemy state.
void EnemySnapshot_ClearIfOtherEncounter(u8 keepEncounterId);
void EnemySnapshot_ClearAll(void);

bool32 EnemySnapshot_IsValidFor(u8 encounterId);

// Debug helper: returns 0 when the stored snapshot is internally consistent.
u16 EnemySnapshot_DebugValidate(void);

#endif // GUARD_ENEMY_SNAPSHOT_H
