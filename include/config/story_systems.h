#ifndef GUARD_CONFIG_STORY_SYSTEMS_H
#define GUARD_CONFIG_STORY_SYSTEMS_H

// Friendship
#define STORY_FRIENDSHIP_MAX        100   // Upper bound for a single character's friendship.
#define STORY_FRIENDSHIP_DEFAULT     50   // Neutral. Used for new games and for pre-system saves.

// Friendship bands. Each value is the highest friendship still inside that band;
// the next band starts at value + 1. They must be strictly increasing (checked at compile time).
#define STORY_FRIENDSHIP_HOSTILE_MAX      19
#define STORY_FRIENDSHIP_UNFRIENDLY_MAX   39
#define STORY_FRIENDSHIP_NEUTRAL_MAX      59
#define STORY_FRIENDSHIP_FRIENDLY_MAX     79

// The rival helps after a solo loss when the rival's band is FRIENDSHIP_BAND_FRIENDLY
// or better. That keeps the cutoff tied to the thresholds above instead of duplicating
// the number in C and in scripts.

// Enemy level scaling for designated evil-organization encounters.
// Before the sixth badge: enemy level = highest party level + STORY_LEVEL_BONUS_BEFORE_BADGE6.
// After the sixth badge: grunts use -STORY_LEVEL_PENALTY_GRUNT, every other rank -STORY_LEVEL_PENALTY_OTHER.
// All results are clamped between 1 and MAX_LEVEL (100).
#define STORY_LEVEL_BONUS_BEFORE_BADGE6    2
#define STORY_LEVEL_PENALTY_GRUNT          5
#define STORY_LEVEL_PENALTY_OTHER          1

// Renown (player reputation). Never allowed below zero. Upper bound of the 24-bit value.
#define STORY_RENOWN_MAX          0xFFFFFF   // 16,777,215. Storage is 24 bits, not u16.

// Renown awarded once per designated encounter, by rank and outcome
// (solo victory / rival-assisted victory / captured). Negative values are the
// capture penalty; Renown is floored at 0 in one place.
#define STORY_RENOWN_GRUNT_SOLO         50
#define STORY_RENOWN_GRUNT_ASSISTED     20
#define STORY_RENOWN_GRUNT_CAPTURE     (-20)
#define STORY_RENOWN_ADMIN_SOLO        100
#define STORY_RENOWN_ADMIN_ASSISTED     40
#define STORY_RENOWN_ADMIN_CAPTURE     (-40)
#define STORY_RENOWN_COMMANDER_SOLO    150
#define STORY_RENOWN_COMMANDER_ASSISTED 60
#define STORY_RENOWN_COMMANDER_CAPTURE (-60)
#define STORY_RENOWN_LEADER_SOLO       250
#define STORY_RENOWN_LEADER_ASSISTED   100
#define STORY_RENOWN_LEADER_CAPTURE   (-100)
// The main boss has its own table. Every branch is a positive reward: the capture/
// bad-relationship branch still ends with the player and rival defeating the boss
// together, so it pays less than a solo win but is never a penalty.
#define STORY_RENOWN_BOSS_SOLO         100
#define STORY_RENOWN_BOSS_ASSISTED      80
#define STORY_RENOWN_BOSS_CAPTURE       50

// Renown paid once when a species is first discovered (its battle starts). One value per
// DNA Samples classification, so the reward never drifts from the approved table.
#define STORY_RENOWN_DISCOVERY_COMMON          500
#define STORY_RENOWN_DISCOVERY_RARE            750
#define STORY_RENOWN_DISCOVERY_EXTREMELY_RARE 1000
#define STORY_RENOWN_DISCOVERY_ARCEUS         2500

// Random special encounters. One roll decides the next wild encounter: four exclusive
// categories, and the remaining rolls keep the normal encounter. Rates are per 10,000
// encounter attempts, so the arithmetic is exact and uses no floating point:
// Common 5%, Rare 3%, Extremely Rare 1.99%, Arceus 0.01% = 10% special, 90% normal.
#define SPECIAL_ENCOUNTER_RATE_COMMON          500
#define SPECIAL_ENCOUNTER_RATE_RARE            300
#define SPECIAL_ENCOUNTER_RATE_EXTREMELY_RARE  199
#define SPECIAL_ENCOUNTER_RATE_ARCEUS            1
#define SPECIAL_ENCOUNTER_RATE_TOTAL          1000
#define SPECIAL_ENCOUNTER_RATE_MAX           10000

// Every special encounter is level 100, random or scripted.
#define SPECIAL_ENCOUNTER_LEVEL                100

#endif // GUARD_CONFIG_STORY_SYSTEMS_H
