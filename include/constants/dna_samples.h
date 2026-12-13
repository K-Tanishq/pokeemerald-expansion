#ifndef GUARD_CONSTANTS_DNA_SAMPLES_H
#define GUARD_CONSTANTS_DNA_SAMPLES_H

// DNA Samples collection: one entry per designated Legendary / Mythical / Ultra Beast
// species. The entries are not bag items; they live in dedicated save data inside the
// former 104-byte Pokédex filler (see struct DnaSamplesSave).
//
// The canonical entry list is src/data/dna_sample_species.h. Its order is the sample
// index (0..DNA_SAMPLE_COUNT-1) used for the save-data bitsets and, later, the
// collection UI.

#define DNA_SAMPLE_COUNT            105   // 94 core Legendary/Mythical + 11 Ultra Beasts
#define DNA_SAMPLE_BITFIELD_BYTES   ((DNA_SAMPLE_COUNT + 7) / 8) // 14 bytes per bitset

// Save format. Bump the version (and add a migration step in src/dna_samples.c) only
// when the meaning of the bitsets changes; the struct itself has reserved bytes so new
// fields can be added without moving anything.
#define DNA_SAMPLES_MAGIC           0x31414E44 // "DNA1" stored little-endian
#define DNA_SAMPLES_VERSION         1

// Species categories. These mirror the flags that already exist on gSpeciesInfo
// (isRestrictedLegendary / isSubLegendary / isMythical / isUltraBeast) instead of
// collapsing everything into one generic "isLegendary" flag.
#define DNA_SAMPLE_CATEGORY_RESTRICTED   0
#define DNA_SAMPLE_CATEGORY_SUB          1
#define DNA_SAMPLE_CATEGORY_MYTHICAL     2
#define DNA_SAMPLE_CATEGORY_ULTRA_BEAST  3
#define DNA_SAMPLE_CATEGORY_COUNT        4

// Per-entry flags.
#define DNA_SAMPLE_FLAG_EVENT_ONLY   (1 << 0) // Story/event encounter only; never a
                                             // random wild grass encounter.

// Renown classification of one collection entry. One class per species, stored in the
// canonical table (src/data/dna_sample_species.h) so the roster and the reward can never
// disagree. The reward value of each class lives in include/config/story_systems.h.
#define DNA_SAMPLE_RENOWN_COMMON          0 // 500
#define DNA_SAMPLE_RENOWN_RARE            1 // 750
#define DNA_SAMPLE_RENOWN_EXTREMELY_RARE  2 // 1,000
#define DNA_SAMPLE_RENOWN_ARCEUS          3 // 2,500, Arceus only
#define DNA_SAMPLE_RENOWN_CLASS_COUNT     4

// Results of DnaSamples_RegisterDiscovery().
#define DNA_DISCOVERY_RESULT_INVALID              0 // Not in the 105-row roster
#define DNA_DISCOVERY_RESULT_ALREADY_DISCOVERED   1 // No reward paid
#define DNA_DISCOVERY_RESULT_NEW                  2 // Discovery recorded and reward paid

#endif // GUARD_CONSTANTS_DNA_SAMPLES_H
