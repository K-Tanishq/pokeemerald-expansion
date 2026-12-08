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

// Renown (player reputation). Never allowed below zero.
#define STORY_RENOWN_MAX          65535   // Upper bound; storage is u16.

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

#endif // GUARD_CONFIG_STORY_SYSTEMS_H
