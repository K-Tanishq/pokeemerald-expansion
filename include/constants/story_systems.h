#ifndef GUARD_CONSTANTS_STORY_SYSTEMS_H
#define GUARD_CONSTANTS_STORY_SYSTEMS_H

// Per-encounter state machine (3 bits each, stored in StorySystemsSave.encounterState).
// Defined with #defines so event scripts can branch on them.
#define EVIL_ENC_NOT_STARTED          0
#define EVIL_ENC_SOLO_LOST            1 // Player lost solo; the branch was chosen
#define EVIL_ENC_RIVAL_BATTLE_PENDING 2
#define EVIL_ENC_RIVAL_BATTLE_LOST    3
#define EVIL_ENC_CAPTURE_PENDING      4
#define EVIL_ENC_CAPTURED             5
#define EVIL_ENC_COMPLETED            6
#define EVIL_ENC_FAILED_LOCKED        7
#define EVIL_ENC_STATE_COUNT          8

// Encounter ids used by scripts. They must match src/data/story_encounters.h.
#define EVIL_ENCOUNTER_PETALBURG_WOODS 1
#define EVIL_ENCOUNTER_RUSTURF_TUNNEL  2

// Renown outcome rows for a designated encounter.
#define EVIL_OUTCOME_SOLO             0
#define EVIL_OUTCOME_ASSISTED         1
#define EVIL_OUTCOME_CAPTURE          2
#define EVIL_OUTCOME_COUNT            3

#endif // GUARD_CONSTANTS_STORY_SYSTEMS_H
