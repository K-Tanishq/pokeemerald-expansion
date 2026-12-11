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
//
// identityHash fingerprints every generated slot of this party by species (the expansion
// uses one species constant per form, so the form is included in the species value). The
// hash is computed again on the freshly generated party before any HP/status is written,
// so a reordered, re-picked or otherwise different party rejects the snapshot instead of
// attaching one Pokémon's condition to another. Level and personality are deliberately
// excluded: level scaling depends on the player's party and can legitimately change
// between attempts, and pool-based parties can be re-picked with different species.
struct EnemySnapshotPartySave
{
    u16 hp[ENEMY_SNAPSHOT_PARTY_SIZE];      // 12  remaining HP, absolute; 0 = fainted
    u16 status[ENEMY_SNAPSHOT_PARTY_SIZE];  // 12  STATUS1 bits at the end of the battle
    u8 enteredMask;                          //  1  bit per party slot that was sent out
    u8 partyCount;                           //  1  party slots generated for this trainer
    u16 identityHash;                        //  2  species/form fingerprint of the party
}; // 28 bytes: 26 data bytes plus 2 bytes that used to be aggregate padding

struct EnemyBattleSnapshotSave
{
    struct EnemySnapshotPartySave party[ENEMY_SNAPSHOT_OPPONENTS]; // 56
    u16 trainerId[ENEMY_SNAPSHOT_OPPONENTS];                       //  4  TRAINER_* that owns each slot
    u8 encounterId;                                                //  1  EVIL_ENCOUNTER_ID_NONE when empty
    u8 valid;                                                      //  1  ENEMY_SNAPSHOT_VALID_MAGIC
    u16 identityCheck;                                             //  2  check over encounter/trainers/parties
}; // 64 bytes (ENEMY_SNAPSHOT_SIZE); no padding

// Result of EnemySnapshot_TryRestore.
//
// NONE:     no pending snapshot, or the stored snapshot belongs to another encounter
//           (the other snapshot is left untouched for its own retry).
// SUCCESS:  the snapshot matched and the entered slots were restored.
// MISMATCH: a snapshot exists for this encounter, but its trainers, party identity or
//           integrity check did not match. Nothing was written.
// FAILED:   the snapshot matched, but the enemy party needed for restoration is missing
//           (not generated). Nothing was written.
enum EnemySnapshotRestoreResult
{
    ENEMY_SNAPSHOT_RESTORE_NONE = 0,
    ENEMY_SNAPSHOT_RESTORE_SUCCESS = 1,
    ENEMY_SNAPSHOT_RESTORE_MISMATCH = 2,
    ENEMY_SNAPSHOT_RESTORE_FAILED = 3,
};

// Captures the enemy side at the end of a battle, before the engine zeroes the enemy
// parties. Only trainer battles that belong to a designated, unfinished encounter are
// recorded. A win clears a snapshot for that same encounter instead of storing one.
//
// One pending retry slot is kept: a loss in a different, still-unresolved encounter does
// not overwrite a valid pending snapshot. The second encounter is simply left without a
// snapshot until the pending one is retried or resolved.
void EnemySnapshot_CaptureAfterBattle(u16 trainerA, u16 trainerB, u32 battleOutcome);

// Applies a snapshot to the opponent parties that have just been generated and
// level-scaled, after battle-start form changes and gPartiesCount[] initialisation.
// Returns an enum EnemySnapshotRestoreResult; only SUCCESS means HP/status were written.
// Unentered party slots are left untouched.
enum EnemySnapshotRestoreResult EnemySnapshot_TryRestore(u8 encounterId, u16 trainerA, u16 trainerB);

// Result of the most recent EnemySnapshot_TryRestore call, for debug validation.
enum EnemySnapshotRestoreResult EnemySnapshot_GetLastRestoreResult(void);

// Clears the snapshot when it belongs to encounterId. Used when an encounter is resolved.
void EnemySnapshot_ClearForEncounter(u8 encounterId);
// Clears a pending snapshot that belongs to a resolved encounter other than
// keepEncounterId. A still-unresolved pending retry is kept, so starting another battle
// cannot destroy it.
void EnemySnapshot_ClearIfResolvedOtherEncounter(u8 keepEncounterId);
void EnemySnapshot_ClearAll(void);

bool32 EnemySnapshot_IsValidFor(u8 encounterId);

// Debug helper: returns 0 when the stored snapshot is internally consistent.
u16 EnemySnapshot_DebugValidate(void);

#endif // GUARD_ENEMY_SNAPSHOT_H
