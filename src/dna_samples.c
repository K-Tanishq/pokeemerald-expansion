#include <stddef.h>

#include "global.h"
#include "dna_samples.h"

#include "enemy_snapshot.h"
#include "story_systems.h" // Renown_Add and STORY_RENOWN_DISCOVERY_*

#include "data/dna_sample_species.h"

// The collection must exactly fill the former Pokédex filler, otherwise every field after
// it in struct SaveBlock2 would move and existing saves would break.
STATIC_ASSERT(sizeof(struct DnaSamplesSave) == 0x68, DnaSamplesSaveSize);
STATIC_ASSERT(sizeof(((struct DnaSamplesSave *)0)->reserved)
              == 0x68 - 0x24 - ENEMY_SNAPSHOT_SIZE, DnaSamplesSaveReservedSize);
// The DNA bitsets and the Phase 5 enemy snapshot share this region; their offsets are part
// of the save format and must not move.
STATIC_ASSERT(offsetof(struct DnaSamplesSave, reserved) == DNA_SAMPLES_RENOWN_HIGH_OFFSET,
              DnaSamplesRenownHighOffset);
STATIC_ASSERT(offsetof(struct DnaSamplesSave, discovered) == 0x05, DnaSamplesDiscoveredOffset);
STATIC_ASSERT(offsetof(struct DnaSamplesSave, defeated) == 0x13, DnaSamplesDefeatedOffset);
STATIC_ASSERT(offsetof(struct DnaSamplesSave, enemySnapshot) == 0x24, DnaSamplesSnapshotOffset);
STATIC_ASSERT(sizeof(struct EnemyBattleSnapshotSave) == ENEMY_SNAPSHOT_SIZE,
              DnaSamplesSnapshotSize);
STATIC_ASSERT(ARRAY_COUNT(sDnaSampleSpecies) == DNA_SAMPLE_COUNT, DnaSampleSpeciesCount);
STATIC_ASSERT(DNA_SAMPLE_COUNT <= 256, DnaSampleIndexFitsU8);

// Save layout guards: the collection replaces the filler byte-for-byte, so the Pokédex,
// SaveBlock2 and SaveBlock1 sizes and the story block offset must stay where they were.
STATIC_ASSERT(FREE_EXTRA_SEEN_FLAGS_SAVEBLOCK2 == FALSE, DnaSamplesSaveBlock2FillerUsed);
STATIC_ASSERT(sizeof(struct Pokedex) == 0x78, DnaSamplesPokedexSize);
STATIC_ASSERT(offsetof(struct Pokedex, dnaSamples) == 0x10, DnaSamplesPokedexOffset);
STATIC_ASSERT(offsetof(struct SaveBlock2, pokedex) == 0x18, DnaSamplesSaveBlock2PokedexOffset);
STATIC_ASSERT(offsetof(struct SaveBlock1, story) == 0x988, DnaSamplesStoryBlockOffset);
#if IS_FRLG
// FRLG SaveBlock1 adds rivalName, the Route 5 Daycare mon and, when FREE_TRAINER_TOWER is
// FALSE, the Trainer Tower fields. SaveBlock2 is the same size as in Emerald.
STATIC_ASSERT(sizeof(struct SaveBlock1) == 0x3D8C, DnaSamplesSaveBlock1Size);
#else
STATIC_ASSERT(sizeof(struct SaveBlock1) == 0x3CD0, DnaSamplesSaveBlock1Size);
#endif
STATIC_ASSERT(sizeof(struct SaveBlock2) == 0xF2C, DnaSamplesSaveBlock2Size);

static struct DnaSamplesSave *DnaSamples_GetSave(void)
{
    return &gSaveBlock2Ptr->pokedex.dnaSamples;
}

static bool32 DnaSamples_HasMagic(const struct DnaSamplesSave *save)
{
    return save->magic == DNA_SAMPLES_MAGIC;
}

void DnaSamples_Init(void)
{
    struct DnaSamplesSave *save = DnaSamples_GetSave();

    memset(save, 0, sizeof(*save));
    save->magic = DNA_SAMPLES_MAGIC;
    save->version = DNA_SAMPLES_VERSION;
}

// Old saves have zeroed filler (or leftover Dex seen flags) where this struct now lives.
// The magic value is what identifies an initialized collection: an all-zero check would
// reject a valid save that simply has no discoveries yet.
//
// The magic test is cheap and is repeated instead of cached per session: the game can
// load an old save after a new one in the same session, and a cache would skip it.
void DnaSamples_EnsureInit(void)
{
    struct DnaSamplesSave *save = DnaSamples_GetSave();

    if (!DnaSamples_HasMagic(save))
    {
        DnaSamples_Init();
        return;
    }

    // Version migrations go here. Version 1 is the first layout, so an older or unknown
    // version is left untouched rather than wiped; only a missing magic reinitializes.
    if (save->version == 0)
        save->version = DNA_SAMPLES_VERSION;
}

s16 DnaSamples_GetIndex(u32 species)
{
    s16 low = 0;
    s16 high = DNA_SAMPLE_COUNT - 1;
    u16 dexNum;

    if (species >= NUM_SPECIES)
        return -1;

    dexNum = gSpeciesInfo[species].natDexNum;

    while (low <= high)
    {
        s16 mid = (low + high) / 2;

        if (sDnaSampleSpecies[mid].dexNum == dexNum)
            return mid;
        if (sDnaSampleSpecies[mid].dexNum < dexNum)
            low = mid + 1;
        else
            high = mid - 1;
    }

    return -1;
}

const struct DnaSampleSpeciesDef *DnaSamples_GetEntry(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return NULL;

    return &sDnaSampleSpecies[sampleIndex];
}

u16 DnaSamples_GetSpecies(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return SPECIES_NONE;

    return sDnaSampleSpecies[sampleIndex].species;
}

u8 DnaSamples_GetCategory(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return DNA_SAMPLE_CATEGORY_COUNT;

    return sDnaSampleSpecies[sampleIndex].category;
}

u8 DnaSamples_GetFlags(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return 0;

    return sDnaSampleSpecies[sampleIndex].flags;
}

u8 DnaSamples_GetRenownClass(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return DNA_SAMPLE_RENOWN_CLASS_COUNT;

    return sDnaSampleSpecies[sampleIndex].renownClass;
}

// --- Renown class views ------------------------------------------------------

// The collection UI groups the roster by Renown class. These helpers scan the existing
// 105-row table on demand, so no second species database and no save field is needed.

u16 DnaSamples_GetClassCount(u8 renownClass)
{
    u16 count = 0;
    u8 i;

    if (renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return 0;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        if (sDnaSampleSpecies[i].renownClass == renownClass)
            count++;
    }

    return count;
}

u16 DnaSamples_GetClassMember(u8 renownClass, s16 memberIndex)
{
    u16 position = 0;
    u8 i;

    if (renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT || memberIndex < 0)
        return SPECIES_NONE;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        if (sDnaSampleSpecies[i].renownClass != renownClass)
            continue;

        if (position == (u16)memberIndex)
            return sDnaSampleSpecies[i].species;

        position++;
    }

    return SPECIES_NONE;
}
u16 DnaSamples_GetClassDiscoveredCount(u8 renownClass)
{
    u16 count = 0;
    u8 i;

    if (renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return 0;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        if (sDnaSampleSpecies[i].renownClass == renownClass && DnaSamples_IsDiscovered(i))
            count++;
    }

    return count;
}

bool32 DnaSamples_IsEventOnly(u8 sampleIndex)
{
    return (DnaSamples_GetFlags(sampleIndex) & DNA_SAMPLE_FLAG_EVENT_ONLY) != 0;
}

bool32 DnaSamples_IsRandomWildEligible(u32 species)
{
    s16 index = DnaSamples_GetIndex(species);

    if (index < 0)
        return FALSE;

    return !DnaSamples_IsEventOnly((u8)index);
}

static bool32 DnaSamples_GetBit(const u8 *bits, u8 index)
{
    return (bits[index >> 3] >> (index & 7)) & 1;
}

static bool32 DnaSamples_SetBit(u8 *bits, u8 index)
{
    u8 mask = 1 << (index & 7);

    if (bits[index >> 3] & mask)
        return FALSE;

    bits[index >> 3] |= mask;
    return TRUE;
}

bool32 DnaSamples_IsDiscovered(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return FALSE;

    DnaSamples_EnsureInit();
    return DnaSamples_GetBit(DnaSamples_GetSave()->discovered, sampleIndex);
}

bool32 DnaSamples_IsDefeated(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return FALSE;

    DnaSamples_EnsureInit();
    return DnaSamples_GetBit(DnaSamples_GetSave()->defeated, sampleIndex);
}

bool32 DnaSamples_IsSpeciesDiscovered(u32 species)
{
    s16 index = DnaSamples_GetIndex(species);

    return (index >= 0) ? DnaSamples_IsDiscovered((u8)index) : FALSE;
}

bool32 DnaSamples_IsSpeciesDefeated(u32 species)
{
    s16 index = DnaSamples_GetIndex(species);

    return (index >= 0) ? DnaSamples_IsDefeated((u8)index) : FALSE;
}

bool32 DnaSamples_MarkDiscovered(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return FALSE;

    DnaSamples_EnsureInit();
    return DnaSamples_SetBit(DnaSamples_GetSave()->discovered, sampleIndex);
}

bool32 DnaSamples_MarkDefeated(u8 sampleIndex)
{
    bool32 newDefeat;

    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return FALSE;

    DnaSamples_EnsureInit();
    newDefeat = DnaSamples_SetBit(DnaSamples_GetSave()->defeated, sampleIndex);

    // Facing a species always leaves a sample, so a defeat can never exist without its
    // discovery bit.
    DnaSamples_SetBit(DnaSamples_GetSave()->discovered, sampleIndex);

    return newDefeat;
}

static u16 DnaSamples_CountBits(const u8 *bits)
{
    u16 count = 0;
    u8 i;
    u8 bit;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        bit = i >> 3;
        if (bits[bit] & (1 << (i & 7)))
            count++;
    }

    return count;
}

u16 DnaSamples_GetDiscoveredCount(void)
{
    DnaSamples_EnsureInit();
    return DnaSamples_CountBits(DnaSamples_GetSave()->discovered);
}

u16 DnaSamples_GetDefeatedCount(void)
{
    DnaSamples_EnsureInit();
    return DnaSamples_CountBits(DnaSamples_GetSave()->defeated);
}

// --- Discovery registration and Renown reward -------------------------------

// One reward per approved classification. Nothing else may read this table.
static const u16 sRenownRewardByClass[DNA_SAMPLE_RENOWN_CLASS_COUNT] =
{
    [DNA_SAMPLE_RENOWN_COMMON]         = STORY_RENOWN_DISCOVERY_COMMON,
    [DNA_SAMPLE_RENOWN_RARE]           = STORY_RENOWN_DISCOVERY_RARE,
    [DNA_SAMPLE_RENOWN_EXTREMELY_RARE] = STORY_RENOWN_DISCOVERY_EXTREMELY_RARE,
    [DNA_SAMPLE_RENOWN_ARCEUS]         = STORY_RENOWN_DISCOVERY_ARCEUS,
};

u16 DnaSamples_GetRenownReward(u8 sampleIndex)
{
    if (sampleIndex >= DNA_SAMPLE_COUNT)
        return 0;
    if (sDnaSampleSpecies[sampleIndex].renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return 0;

    return sRenownRewardByClass[sDnaSampleSpecies[sampleIndex].renownClass];
}

// The discovery bit is the one-time guard, so the order is: mark first, then pay. A mark
// that changes nothing means an earlier encounter (or another form of the same species)
// already paid, and a second reward is impossible even if two battle-start paths both run.
// Renown_Add cannot fail, so no state can end up marked but unpaid.
u8 DnaSamples_RegisterDiscovery(u32 species)
{
    s16 index = DnaSamples_GetIndex(species);
    u16 reward;

    if (index < 0)
        return DNA_DISCOVERY_RESULT_INVALID;

    reward = DnaSamples_GetRenownReward((u8)index);
    if (reward == 0)
        return DNA_DISCOVERY_RESULT_INVALID;

    if (!DnaSamples_MarkDiscovered((u8)index))
        return DNA_DISCOVERY_RESULT_ALREADY_DISCOVERED;

    Renown_Add(reward);
    return DNA_DISCOVERY_RESULT_NEW;
}

// --- Debug/verification -----------------------------------------------------

// Category implied by the existing gSpeciesInfo flags, so the table can be validated
// against the engine instead of duplicating its data blindly.
static u8 DnaSamples_CategoryFromSpeciesInfo(u32 species)
{
    const struct SpeciesInfo *info = &gSpeciesInfo[species];

    if (info->isParadox)
        return DNA_SAMPLE_CATEGORY_COUNT; // Paradox must not be designated
    if (info->isUltraBeast)
        return DNA_SAMPLE_CATEGORY_ULTRA_BEAST;
    if (info->isMythical)
        return DNA_SAMPLE_CATEGORY_MYTHICAL;
    if (info->isRestrictedLegendary)
        return DNA_SAMPLE_CATEGORY_RESTRICTED;
    if (info->isSubLegendary)
        return DNA_SAMPLE_CATEGORY_SUB;

    return DNA_SAMPLE_CATEGORY_COUNT;
}

u16 DnaSamples_DebugValidate(void)
{
    u16 problems = 0;
    u16 previousDex = 0;
    u8 i;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        const struct DnaSampleSpeciesDef *entry = &sDnaSampleSpecies[i];
        u16 dexNum;
        u8 category;

        if (entry->species >= NUM_SPECIES)
        {
            problems++;
            continue;
        }

        dexNum = gSpeciesInfo[entry->species].natDexNum;

        // Sorted ascending, no duplicates.
        if (i > 0 && dexNum <= previousDex)
            problems++;
        previousDex = dexNum;

        if (entry->dexNum != dexNum)
            problems++;

        if (entry->category >= DNA_SAMPLE_CATEGORY_COUNT)
            problems++;

        if (entry->renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
            problems++;

        category = DnaSamples_CategoryFromSpeciesInfo(entry->species);
        if (category != entry->category)
            problems++;

        if (gSpeciesInfo[entry->species].isParadox)
            problems++;
    }

    return problems;
}
