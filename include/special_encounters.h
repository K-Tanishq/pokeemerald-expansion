#ifndef GUARD_SPECIAL_ENCOUNTERS_H
#define GUARD_SPECIAL_ENCOUNTERS_H

#include "gba/types.h"
#include "pokemon.h"

#include "constants/dna_samples.h"

// Returned by the roll and class lookups when no approved category applies. It is one past
// the last real DNA Samples Renown class.
#define SPECIAL_ENCOUNTER_CLASS_NONE DNA_SAMPLE_RENOWN_CLASS_COUNT

// One encounter attempt has one outcome: a category of the approved roster, or a normal
// encounter. A category never overlaps another, and the total is exactly
// SPECIAL_ENCOUNTER_RATE_TOTAL.
u8 SpecialEncounters_GetClassForRoll(u32 roll);

// Species of one category, in DNA Samples table order. Count and index make the uniform
// species pick testable without random rolls.
u16 SpecialEncounters_GetClassSpeciesCount(u8 renownClass);
enum Species SpecialEncounters_GetClassSpecies(u8 renownClass, u16 index);

// TRUE for any of the 105 approved species, in any alternate form.
bool32 SpecialEncounters_IsSpecialSpecies(u32 species);
// TRUE for the same 105 species: no ball can catch them, Master Ball included.
bool32 SpecialEncounters_IsUncatchable(u32 species);

// Session flag for the current wild battle: TRUE while it is against a designated special
// species. Used by capture and run-away checks as a fallback to the species lookup.
void SpecialEncounters_SetCurrentBattleSpecial(bool32 value);
bool32 SpecialEncounters_IsCurrentBattleSpecial(void);
// Renown class of a species, or SPECIAL_ENCOUNTER_CLASS_NONE.
u8 SpecialEncounters_GetSpeciesClass(u32 species);

// Raises the level of a designated species to SPECIAL_ENCOUNTER_LEVEL and recalculates its
// stats. Any other species is left untouched.
void SpecialEncounters_EnforceLevel(struct Pokemon *mon);

// Shared wild encounter hook. Rolls the 10% chance (or uses the debug force), creates the
// species at level 100 and registers its discovery. Returns the created species, or
// SPECIES_NONE when this attempt stays a normal encounter. Call it from an encounter
// generation point only, never from a trainer or scripted battle.
enum Species SpecialEncounters_TrySpawnWildMon(void);

// Called once with the final battle outcome before the enemy party is cleared. Only a
// battle created by SpecialEncounters_TrySpawnWildMon() and won by the player registers
// its actual opponent species as defeated. Running away, losing, or any other outcome
// leaves it discovered but not defeated. Returns TRUE only when the defeat bit was newly
// set. Safe to call more than once: the per-battle marker is consumed on the first call.
bool32 SpecialEncounters_RegisterDefeatAfterBattle(u32 battleOutcome);

// Debug only: the next suitable wild encounter becomes this species. Returns FALSE and
// clears the request when the species is not in the roster.
bool32 SpecialEncounters_Debug_ForceSpecies(u32 species);
u32 SpecialEncounters_Debug_GetForcedSpecies(void);
u32 SpecialEncounters_Debug_GetLastSpecies(void);
void SpecialEncounters_Debug_RecordEncounter(u32 species);

#endif // GUARD_SPECIAL_ENCOUNTERS_H
