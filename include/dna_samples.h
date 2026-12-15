#ifndef GUARD_DNA_SAMPLES_H
#define GUARD_DNA_SAMPLES_H

#include "gba/types.h"
#include "constants/dna_samples.h"
#include "constants/species.h"
#include "enemy_snapshot.h"

// Occupies the whole former 104-byte Pokédex filler (struct Pokedex.filler[0x68]), so
// struct Pokedex / struct SaveBlock2 keep their size and every field offset. Never grows
// SaveBlock1 or SaveBlock2.
//
//   0x00 u32 magic                  "DNA1"
//   0x04 u8  version                DNA_SAMPLES_VERSION
//   0x05 u8  discovered[14]         1 bit per sample index
//   0x13 u8  defeated[14]           1 bit per sample index
//   0x21 u8  padding[3]              aligns the snapshot to the ABI aggregate alignment
//   0x24 struct EnemyBattleSnapshotSave enemySnapshot  Phase 5 retry state (64 bytes)
//   0x64 u8  reserved[4]            reserved[0] = high 8 bits of Renown (see
//                                   DnaSamplesRenownHighOffset); [1..3] unused
//
// A zeroed region is not a valid collection: magic identifies an initialized save, so a
// legitimate save with zero discoveries and zero defeats is still detected as valid.
struct DnaSamplesSave
{
    u32 magic;
    u8 version;
    u8 discovered[DNA_SAMPLE_BITFIELD_BYTES];
    u8 defeated[DNA_SAMPLE_BITFIELD_BYTES];
    struct EnemyBattleSnapshotSave enemySnapshot;
    u8 reserved[0x68 - 0x24 - sizeof(struct EnemyBattleSnapshotSave)];
};

// One canonical collection entry. The table in src/data/dna_sample_species.h is sorted
// by dexNum ascending so a species (or any of its alternate forms) can be resolved with
// a binary search on its national dex number.
struct DnaSampleSpeciesDef
{
    u16 dexNum;       // National dex number (NATIONAL_DEX_* value)
    u16 species;      // Canonical base species constant
    u8 category;      // DNA_SAMPLE_CATEGORY_*
    u8 flags;         // DNA_SAMPLE_FLAG_*
    u8 renownClass;   // DNA_SAMPLE_RENOWN_*
};

// reserved[0] holds the high 8 bits of the story Renown value. Renown_Get/Renown_Set in
// src/story_systems.c own this byte; it must never be read or written before
// DnaSamples_EnsureInit() has validated (or reinitialized) this block.
#define DNA_SAMPLES_RENOWN_HIGH_OFFSET  0x64

void DnaSamples_Init(void);
void DnaSamples_EnsureInit(void);

// Sample index for a species (alternate forms map to their base entry), or -1.
s16 DnaSamples_GetIndex(u32 species);
const struct DnaSampleSpeciesDef *DnaSamples_GetEntry(u8 sampleIndex);

u16 DnaSamples_GetSpecies(u8 sampleIndex);
u8 DnaSamples_GetCategory(u8 sampleIndex);
u8 DnaSamples_GetFlags(u8 sampleIndex);
// Approved Renown classification (DNA_SAMPLE_RENOWN_*), or DNA_SAMPLE_RENOWN_CLASS_COUNT
// for an invalid index.
u8 DnaSamples_GetRenownClass(u8 sampleIndex);
bool32 DnaSamples_IsEventOnly(u8 sampleIndex);

// TRUE when the species has a collection entry and may appear as a normal wild grass
// encounter. Event-only species (Groudon, Kyogre, Rayquaza) are excluded.
bool32 DnaSamples_IsRandomWildEligible(u32 species);

bool32 DnaSamples_IsDiscovered(u8 sampleIndex);
bool32 DnaSamples_IsDefeated(u8 sampleIndex);
bool32 DnaSamples_IsSpeciesDiscovered(u32 species);
bool32 DnaSamples_IsSpeciesDefeated(u32 species);

// Both return TRUE only when the bit was newly set. Defeating a species also records its
// discovery, because facing it necessarily left a sample.
bool32 DnaSamples_MarkDiscovered(u8 sampleIndex);
bool32 DnaSamples_MarkDefeated(u8 sampleIndex);

u16 DnaSamples_GetDiscoveredCount(void);
u16 DnaSamples_GetDefeatedCount(void);

// Read-only helpers for the collection UI, grouped by Renown class (DNA_SAMPLE_RENOWN_*),
// not by DNA_SAMPLE_CATEGORY_*. An invalid class returns 0 or SPECIES_NONE.
// Members are returned in roster (national dex) order. A negative or out-of-range member
// index returns SPECIES_NONE.
u16 DnaSamples_GetClassCount(u8 renownClass);
u16 DnaSamples_GetClassMember(u8 renownClass, s16 memberIndex);
u16 DnaSamples_GetClassDiscoveredCount(u8 renownClass);

// Renown reward of one sample index (0 for an invalid index or class).
u16 DnaSamples_GetRenownReward(u8 sampleIndex);

// Registers a first discovery and pays its Renown exactly once. The species may be any
// alternate form: lookups use the national dex number. The discovery bit is written
// before the reward, and only a bit that was newly set pays, so repeated calls, a second
// encounter path or another form can never pay twice. Returns DNA_DISCOVERY_RESULT_*.
// An unknown species changes no save data.
u8 DnaSamples_RegisterDiscovery(u32 species);

// Debug helper: returns 0 when every table entry is sorted, matches the species flags in
// gSpeciesInfo, and no Paradox species leaked into the table.
u16 DnaSamples_DebugValidate(void);

#endif // GUARD_DNA_SAMPLES_H
