#ifndef GUARD_CONSTANTS_ENEMY_SNAPSHOT_H
#define GUARD_CONSTANTS_ENEMY_SNAPSHOT_H

// Persistent enemy battle state for a designated evil-organization encounter.
//
// One snapshot is stored per save file, keyed by encounter id. It covers both opponent
// slots of a battle because two designated trainers in one double battle share one
// encounter (and therefore one snapshot).
#define ENEMY_SNAPSHOT_OPPONENTS   2
#define ENEMY_SNAPSHOT_PARTY_SIZE  6   // Must equal PARTY_SIZE; asserted in src/enemy_snapshot.c

// Marks a snapshot as populated. A zeroed region means "no snapshot", so a stale or
// uninitialised byte pattern can never be restored.
#define ENEMY_SNAPSHOT_VALID_MAGIC 0xA5

// Snapshot slot order. Slot 0 is the first designated opponent, slot 1 the second one.
#define ENEMY_SNAPSHOT_SLOT_OPPONENT_A 0
#define ENEMY_SNAPSHOT_SLOT_OPPONENT_B 1

// Exact size of struct EnemyBattleSnapshotSave (see include/enemy_snapshot.h).
// The struct has no padding: 2 * 28 party bytes + 4 trainerId + encounterId + valid
// + the 2-byte identity check = 64 bytes.
#define ENEMY_SNAPSHOT_SIZE 0x40

#endif // GUARD_CONSTANTS_ENEMY_SNAPSHOT_H
