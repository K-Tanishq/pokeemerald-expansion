#include "global.h"
#include "special_encounters.h"

#include "battle.h"
#include "dna_samples.h"
#include "global.fieldmap.h"
#include "pokemon.h"
#include "random.h"
#include "wild_encounter.h"

#include "config/story_systems.h"
#include "constants/battle.h"
#include "constants/layouts.h"
#include "constants/species.h"

// The four category rates must fill exactly the special total, and the special total must be
// exactly one tenth of one roll's range. A change that breaks the 10% / 90% split fails the
// build instead of drifting silently.
STATIC_ASSERT(SPECIAL_ENCOUNTER_RATE_COMMON + SPECIAL_ENCOUNTER_RATE_RARE
              + SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE + SPECIAL_ENCOUNTER_RATE_ARCEUS
              == SPECIAL_ENCOUNTER_RATE_TOTAL, SpecialEncounterRatesAddUp);
STATIC_ASSERT(SPECIAL_ENCOUNTER_RATE_TOTAL * 10 == SPECIAL_ENCOUNTER_RATE_MAX,
              SpecialEncounterTotalIsTenPercent);

// Set by the debug menu. It is not save data: a forced species only affects the next wild
// encounter in the current session.
static EWRAM_DATA enum Species sForcedSpecies = SPECIES_NONE;

// Last species created by any special encounter path (wild or scripted). Used by the
// debug inspect screen after the forced request has been consumed.
static EWRAM_DATA enum Species sLastSpecialSpecies = SPECIES_NONE;

// TRUE while the current wild battle is against a designated special species. This is a
// session flag, not save data: it lets capture and run-away checks work even when the
// species view in the battle structures is not yet populated or has changed form.
static EWRAM_DATA bool32 sCurrentBattleIsSpecial = FALSE;

// Species of the current battle when it was created by SpecialEncounters_TrySpawnWildMon().
// SPECIES_NONE for every other battle: static Legendary encounters (scripted wild battles),
// ordinary wild encounters and trainer battles. This is the marker used for defeat
// registration; sCurrentBattleIsSpecial above also covers scripted Legendary battles.
static EWRAM_DATA enum Species sCurrentBattleDnaSpecies = SPECIES_NONE;

// The Battle Pike and the Battle Pyramid create their own encounter from a generated
// species, so a special encounter there would be overwritten and its discovery paid for a
// battle that never happens. Every other wild encounter source is supported.
static bool32 IsBattleFacilityEncounter(void)
{
    return gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PIKE_ROOM_WILD_MONS
        || gMapHeader.mapLayoutId == LAYOUT_BATTLE_FRONTIER_BATTLE_PYRAMID_FLOOR;
}

u8 SpecialEncounters_GetClassForRoll(u32 roll)
{
    if (roll < SPECIAL_ENCOUNTER_RATE_COMMON)
        return DNA_SAMPLE_RENOWN_COMMON;
    roll -= SPECIAL_ENCOUNTER_RATE_COMMON;

    if (roll < SPECIAL_ENCOUNTER_RATE_RARE)
        return DNA_SAMPLE_RENOWN_RARE;
    roll -= SPECIAL_ENCOUNTER_RATE_RARE;

    if (roll < SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE)
        return DNA_SAMPLE_RENOWN_EXTREMELY_RARE;
    roll -= SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE;

    if (roll < SPECIAL_ENCOUNTER_RATE_ARCEUS)
        return DNA_SAMPLE_RENOWN_ARCEUS;

    // The remaining rolls keep the normal encounter. There is no fifth category.
    return SPECIAL_ENCOUNTER_CLASS_NONE;
}

u16 SpecialEncounters_GetClassSpeciesCount(u8 renownClass)
{
    u16 count = 0;
    u8 i;

    if (renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return 0;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        if (DnaSamples_GetRenownClass(i) == renownClass)
            count++;
    }

    return count;
}

enum Species SpecialEncounters_GetClassSpecies(u8 renownClass, u16 index)
{
    u8 i;

    if (renownClass >= DNA_SAMPLE_RENOWN_CLASS_COUNT)
        return SPECIES_NONE;

    for (i = 0; i < DNA_SAMPLE_COUNT; i++)
    {
        if (DnaSamples_GetRenownClass(i) != renownClass)
            continue;

        if (index == 0)
            return DnaSamples_GetSpecies(i);
        index--;
    }

    return SPECIES_NONE;
}

bool32 SpecialEncounters_IsSpecialSpecies(u32 species)
{
    return DnaSamples_GetIndex(species) >= 0;
}

bool32 SpecialEncounters_IsUncatchable(u32 species)
{
    // The roster itself is the guarantee: a catch rate can be bypassed, a roster check
    // cannot, and it covers every alternate form through the national dex lookup.
    return SpecialEncounters_IsSpecialSpecies(species);
}

u8 SpecialEncounters_GetSpeciesClass(u32 species)
{
    s16 index = DnaSamples_GetIndex(species);

    if (index < 0)
        return SPECIAL_ENCOUNTER_CLASS_NONE;

    return DnaSamples_GetRenownClass((u8)index);
}

void SpecialEncounters_EnforceLevel(struct Pokemon *mon)
{
    enum Species species;
    u8 level = SPECIAL_ENCOUNTER_LEVEL;
    u32 exp;
    u16 maxHp;

    if (!GetMonData(mon, MON_DATA_SANITY_HAS_SPECIES))
        return;

    species = GetMonData(mon, MON_DATA_SPECIES);
    if (!SpecialEncounters_IsSpecialSpecies(species))
        return;

    if (GetMonData(mon, MON_DATA_LEVEL) == SPECIAL_ENCOUNTER_LEVEL)
        return;

    // CalculateMonStats derives the level from experience and writes it back, so the
    // experience of level 100 is set first. The encounter is new, so it keeps full HP.
    exp = gExperienceTables[gSpeciesInfo[species].growthRate][SPECIAL_ENCOUNTER_LEVEL];
    SetMonData(mon, MON_DATA_EXP, &exp);
    SetMonData(mon, MON_DATA_LEVEL, &level);
    CalculateMonStats(mon);

    maxHp = GetMonData(mon, MON_DATA_MAX_HP);
    SetMonData(mon, MON_DATA_HP, &maxHp);
}

// One uniform species inside the selected category. Discovery state is deliberately not
// consulted, so a species can appear again after it was registered. Arceus is its own
// category with a single entry, so it can never receive the Extremely Rare chance.
static enum Species RollSpecialSpecies(void)
{
    u8 renownClass = SpecialEncounters_GetClassForRoll(Random() % SPECIAL_ENCOUNTER_RATE_MAX);
    u16 count;

    if (renownClass >= SPECIAL_ENCOUNTER_CLASS_NONE)
        return SPECIES_NONE;

    count = SpecialEncounters_GetClassSpeciesCount(renownClass);
    if (count == 0)
        return SPECIES_NONE;

    return SpecialEncounters_GetClassSpecies(renownClass, Random() % count);
}

enum Species SpecialEncounters_TrySpawnWildMon(void)
{
    enum Species species;

    if (IsBattleFacilityEncounter())
        return SPECIES_NONE;

    if (sForcedSpecies != SPECIES_NONE)
    {
        species = sForcedSpecies;
        sForcedSpecies = SPECIES_NONE;
    }
    else
    {
        species = RollSpecialSpecies();
        if (species == SPECIES_NONE)
            return SPECIES_NONE;
    }

    // Level 100 and the discovery belong to this one point, so a random encounter and a
    // scripted encounter share the same level rule and the same one-time reward.
    CreateWildMon(species, SPECIAL_ENCOUNTER_LEVEL);
    DnaSamples_RegisterDiscovery(species);

    sLastSpecialSpecies = species;
    sCurrentBattleIsSpecial = TRUE;
    sCurrentBattleDnaSpecies = species;

    return species;
}

bool32 SpecialEncounters_RegisterDefeatAfterBattle(u32 battleOutcome)
{
    enum Species trackedSpecies = sCurrentBattleDnaSpecies;
    enum Species actualSpecies;
    s16 trackedIndex;
    s16 actualIndex;

    sCurrentBattleDnaSpecies = SPECIES_NONE;

    if (trackedSpecies == SPECIES_NONE)
        return FALSE;
    if (battleOutcome != B_OUTCOME_WON)
        return FALSE;
    if (gBattleTypeFlags & BATTLE_TYPE_TRAINER)
        return FALSE;
    if (!GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SANITY_HAS_SPECIES))
        return FALSE;

    actualSpecies = GetMonData(&gParties[B_TRAINER_OPPONENT_A][0], MON_DATA_SPECIES);
    trackedIndex = DnaSamples_GetIndex(trackedSpecies);
    actualIndex = DnaSamples_GetIndex(actualSpecies);
    if (trackedIndex < 0 || actualIndex < 0 || trackedIndex != actualIndex)
        return FALSE;

    return DnaSamples_MarkDefeated((u8)actualIndex);
}

bool32 SpecialEncounters_Debug_ForceSpecies(u32 species)
{
    if (!SpecialEncounters_IsSpecialSpecies(species))
    {
        sForcedSpecies = SPECIES_NONE;
        return FALSE;
    }

    sForcedSpecies = species;
    return TRUE;
}

u32 SpecialEncounters_Debug_GetForcedSpecies(void)
{
    return sForcedSpecies;
}

u32 SpecialEncounters_Debug_GetLastSpecies(void)
{
    return sLastSpecialSpecies;
}

void SpecialEncounters_Debug_RecordEncounter(u32 species)
{
    if (SpecialEncounters_IsSpecialSpecies(species))
    {
        sLastSpecialSpecies = species;
        sCurrentBattleIsSpecial = TRUE;
    }
    else
    {
        sCurrentBattleIsSpecial = FALSE;
    }
}

void SpecialEncounters_SetCurrentBattleSpecial(bool32 value)
{
    sCurrentBattleIsSpecial = value;
}

bool32 SpecialEncounters_IsCurrentBattleSpecial(void)
{
    return sCurrentBattleIsSpecial;
}
