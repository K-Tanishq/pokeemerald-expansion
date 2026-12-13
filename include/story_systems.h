#ifndef GUARD_STORY_SYSTEMS_H
#define GUARD_STORY_SYSTEMS_H

#include "gba/types.h"
#include "config/story_systems.h"
#include "constants/story_characters.h"
#include "constants/story_systems.h"

// Number of evil-organization encounters that can be tracked independently.
// 64 encounters * 3 bits = 24 bytes of state; one reward-paid bit each = 8 bytes.
#define STORY_ENC_MAX             64
#define STORY_ENC_STATE_BYTES     ((STORY_ENC_MAX * 3 + 7) / 8)
#define STORY_ENC_REWARD_BYTES    ((STORY_ENC_MAX + 7) / 8)

// Overlays the former SaveBlock1 filler1[0x34] (previously unused Dex seen flags),
// so sizeof(struct SaveBlock1) is unchanged and existing saves stay loadable.
struct StorySystemsSave
{
    u8 friendship[STORY_CHAR_COUNT];                  // 16
    u16 renown;                                       //  2
    u8 encounterState[STORY_ENC_STATE_BYTES];         // 24
    u8 encounterRewardBits[STORY_ENC_REWARD_BYTES];   //  8
    u8 activeEncounterId;                             //  1  EVIL_ENCOUNTER_ID_NONE when inactive
    u8 reserved0;                                     //  1  keeps the struct at 52 bytes
}; // 52 bytes

// Ranks of designated evil-organization encounters.
enum EvilEncounterRank
{
    EVIL_RANK_GRUNT = 0,
    EVIL_RANK_ADMIN,
    EVIL_RANK_COMMANDER,
    EVIL_RANK_LEADER,
    EVIL_RANK_BOSS,
    EVIL_RANK_COUNT
};

// Encounter ids start at 1 so a zeroed save (and the default value of
// VAR_STORY_ACTIVE_ENCOUNTER) means "no encounter active".
#define EVIL_ENCOUNTER_ID_NONE 0

// Results of StorySys_BeginEncounter / StorySys_BeginEncounterForDouble.
#define EVIL_ENCOUNTER_RESULT_INVALID 0xFFFF // Neither trainer is designated
#define EVIL_ENCOUNTER_RESULT_BLOCKED 0xFFFE // Already completed/captured/locked

// One row per designated encounter. Lives in src/data/story_encounters.h.
struct EvilEncounterDef
{
    u16 trainerId;   // TRAINER_* constant
    u8 rank;         // enum EvilEncounterRank
    u8 encounterId;  // unique, < STORY_ENC_MAX
};

void StorySystems_Init(void);
// Called when a save is loaded. Lets the next accessor re-run the pre-system blank
// check, so loading a different save in the same session gets its own initialization.
void StorySystems_OnSaveLoad(void);

// Friendship. Every story award should go through Friendship_AddOnce so a scene
// cannot be replayed for the same points.
u8 Friendship_Get(u8 character);
u8 Friendship_GetBand(u8 character);
bool32 Friendship_AddOnce(u8 character, s16 delta, u16 flagId);

// Renown. One unsigned 24-bit value, clamped to 0..STORY_RENOWN_MAX. It is stored as the
// low 16 bits in struct StorySystemsSave.renown plus the high 8 bits in
// struct DnaSamplesSave.reserved[0]; always use these functions, never the two halves.
// Renown_Get initializes the DNA Samples block first, so the high byte is never read from
// uninitialized memory.
u32 Renown_Get(void);
void Renown_Set(u32 value);
void Renown_Add(s32 delta);
// Floored at zero, clamped at the maximum, and paid once per guard flag.
bool32 Renown_AddOnce(s16 delta, u16 flagId);

// Evil-organization encounters
const struct EvilEncounterDef *EvilEncounter_GetDef(u16 trainerId);
const struct EvilEncounterDef *EvilEncounter_GetDefById(u8 encounterId);

// Battle-facing accessors for the enemy battle-state snapshot. GetActiveEncounterId()
// returns EVIL_ENCOUNTER_ID_NONE when no encounter is battle-scoped; the trainer variant
// returns the id of the designated encounter that owns a TRAINER_* id (or NONE).
u8 StorySys_GetActiveEncounterId(void);
u8 StorySys_GetEncounterIdForTrainer(u16 trainerId);

// Per-encounter state machine.
u8 EvilEncounter_GetState(u8 encounterId);
void EvilEncounter_SetState(u8 encounterId, u8 state);

// Renown is awarded through the encounter id so it can never pay twice.
bool32 Renown_AwardEncounter(u8 encounterId, u8 outcome);
u8 EvilEncounter_GetHighestPartyLevel(void);
u8 EvilEncounter_CalculateLevel(u8 rank, u8 highestPartyLevel, bool32 hasSixthBadge);
// Levels the opponent parties already generated in DoTrainerBattle. Each slot is scaled
// only when that slot's trainer is designated, so an unrelated AI partner in opponent B
// is never touched. opponentBCreated mirrors DoTrainerBattle's party-creation condition.
void EvilEncounter_ScaleOpponentParties(u16 trainerA, u16 trainerB, bool32 opponentBCreated);

// Script specials. Inputs are VAR_0x8004..VAR_0x8006, results are VAR_RESULT.
// Marks the encounter whose trainer id is in VAR_0x8004 as active (save struct plus
// the VAR_STORY_ACTIVE_ENCOUNTER script mirror). Result is the encounter id, or
// EVIL_ENCOUNTER_RESULT_INVALID when the trainer is not designated and
// EVIL_ENCOUNTER_RESULT_BLOCKED when the encounter is already resolved.
void StorySys_BeginEncounter(void);
// Same, but also reads the second opponent's trainer id from VAR_0x8005. A double battle
// with two designated opponents is one encounter: both trainers must map to the same
// encounter id in src/data/story_encounters.h, and either id resolves to it.
void StorySys_BeginEncounterForDouble(void);
// Clears the active encounter (save struct and VAR_STORY_ACTIVE_ENCOUNTER). Result is
// the encounter id that was cleared, or EVIL_ENCOUNTER_ID_NONE if none was active.
void StorySys_EndEncounter(void);
// Clears the same state without touching VAR_RESULT. Also used by the trainer-battle
// loss path through StorySys_HandleBattleLoss.
void StorySys_ClearActiveEncounter(void);
// Called from the trainer-battle loss path; clears only if either opponent belongs to the
// active encounter, so an unrelated whiteout leaves an overworld encounter intact.
void StorySys_HandleBattleLoss(u16 trainerA, u16 trainerB);
// Good branch: validates the active encounter and the rival's friendship band internally,
// then arms rival help (sets B_FLAG_NO_WHITEOUT).
void StorySys_EnableRivalHelp(void);
// Arms the same no-whiteout flag without a friendship check, so an unfriendly rival can
// run the capture scene after a loss instead of the player blacking out.
void StorySys_EnableLossScene(void);
// Loss branch: records EVIL_ENC_SOLO_LOST, disarms the no-whiteout flag and clears the
// active encounter id (the saved state is what a retry re-enters later).
void StorySys_EncounterLost(void);
// Victory branch: awards Renown once for the active encounter and marks it COMPLETED.
// Outcome (EVIL_OUTCOME_*) is in VAR_0x8004. Refuses to touch an encounter that is
// already COMPLETED, CAPTURED or FAILED_LOCKED, so a re-triggered script cannot pay twice.
void StorySys_CompleteEncounter(void);
// Encounter id in VAR_0x8004, state in VAR_RESULT (0xFFFF for an invalid id).
void StorySys_GetEncounterState(void);
void StorySys_GetFriendship(void);
void StorySys_GetFriendshipBand(void);
void StorySys_AddFriendshipOnce(void);
// gSpecialVar_Result is u16, so a script reads the full value in two parts:
// GetRenown returns the low 16 bits and GetRenownHigh the bits above them (0..255).
void StorySys_GetRenown(void);
void StorySys_GetRenownHigh(void);
void StorySys_AddRenownOnce(void);
// Debug only. Full value from VAR_0x8004 (low 16 bits) and VAR_0x8005 (high 8 bits).
// Result is the low 16 bits of the stored value.
void StorySys_Debug_SetRenown(void);

// Debug/verification specials, not for story scripts.
void StorySys_Debug_SetFriendship(void);
void StorySys_Debug_GetScaledLevel(void);
// Returns 0 when the DNA sample table matches gSpeciesInfo (see DnaSamples_DebugValidate).
void StorySys_Debug_ValidateDnaSamples(void);
// Returns 0 when the stored enemy battle-state snapshot is internally consistent.
void StorySys_Debug_ValidateEnemySnapshot(void);
// Debug only. Species in VAR_0x8004. Result is 0 (not in the roster), 1 (in the roster,
// not discovered) or 2 (discovered).
void StorySys_Debug_GetDiscovery(void);
// Debug only. Registers a discovery without a battle; species in VAR_0x8004, result is
// DNA_DISCOVERY_RESULT_* (0 invalid, 1 already discovered, 2 new).
void StorySys_Debug_RegisterDiscovery(void);
// Debug only. Species in VAR_0x8004. Result is 1 when the species is in the roster and is
// now the next suitable wild encounter, 0 when the roster does not contain it. The forced
// encounter uses the real wild encounter path: level 100, uncatchable, one-time reward.
void StorySys_Debug_ForceSpecialEncounter(void);
// Encounter id in VAR_0x8004. Clears the state, the one-shot reward bit and any pending
// enemy snapshot for that encounter, so the assisted branch can be played again. Renown
// and friendship are kept. Result is the new state, or 0xFFFF for an unknown id.
void StorySys_Debug_ResetEncounter(void);

#endif // GUARD_STORY_SYSTEMS_H
