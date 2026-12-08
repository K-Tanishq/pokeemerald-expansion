#ifndef GUARD_CONSTANTS_STORY_CHARACTERS_H
#define GUARD_CONSTANTS_STORY_CHARACTERS_H

// Characters that keep an independent friendship value (0-100).
// Defined with #defines rather than an enum so event scripts can use the names too.
// Keep the count at 16: struct StorySystemsSave reserves exactly 16 bytes for it and
// STATIC_ASSERTs its total size (see include/story_systems.h).
#define STORY_CHAR_RIVAL        0
#define STORY_CHAR_PROFESSOR    1
#define STORY_CHAR_STEVEN       2
#define STORY_CHAR_WALLY        3
#define STORY_CHAR_MAXIE        4
#define STORY_CHAR_ARCHIE       5
#define STORY_CHAR_ROXANNE      6
#define STORY_CHAR_NORMAN       7
#define STORY_CHAR_ZINNIA       8
#define STORY_CHAR_LOOKER       9
#define STORY_CHAR_SCOTT       10
#define STORY_CHAR_WATTSON     11
#define STORY_CHAR_SIDNEY      12
#define STORY_CHAR_PHOEBE      13
#define STORY_CHAR_GLACIA      14
#define STORY_CHAR_DRAKE       15
#define STORY_CHAR_COUNT       16

// Friendship bands. Keep in sync with the thresholds in include/config/story_systems.h.
#define FRIENDSHIP_BAND_HOSTILE      0
#define FRIENDSHIP_BAND_UNFRIENDLY   1
#define FRIENDSHIP_BAND_NEUTRAL      2
#define FRIENDSHIP_BAND_FRIENDLY     3
#define FRIENDSHIP_BAND_BEST_FRIEND  4
#define FRIENDSHIP_BAND_COUNT        5

#define FRIENDSHIP_BAND_INVALID     0xFF

#endif // GUARD_CONSTANTS_STORY_CHARACTERS_H
