I now have a comprehensive understanding of the codebase. I have all the information needed to provide a detailed analysis. Here is my complete analysis.

---

# Pokémon Emerald Expansion Codebase Analysis

## Overview of the Codebase Layout

The project is a C/assembly decompilation-based ROM hack of Pokémon Emerald. Key directories:

| Directory | Purpose |
|-----------|---------|
| `src/` | C source code (game logic, battle, field, data loading) |
| `include/` | C header files (structs, enums, function declarations) |
| `include/constants/` | Game-wide constant enums/defines (species, types, abilities, moves, maps, regions) |
| `data/` | Raw data (map headers/events, graphics PNGs, scripts, battle anims, sound) |
| `data/maps/` | Per-map files: `header.inc`, `events.inc`, `connections.inc`, `map.json` |
| `graphics/pokemon/` | Pokémon sprite/animation source PNGs and palettes |
| `docs/tutorials/` | Beginner guides (e.g. `how_to_new_pokemon.md`, `how_to_new_move.md`) |

---

## 1. How Pokémon Species Are Defined and Registered

### Relevant file paths
- `include/constants/species.h` — the `enum Species` ID list
- `include/pokemon.h` — `struct SpeciesInfo`, `gSpeciesInfo[]` declaration
- `src/data/pokemon/species_info.h` — the actual `gSpeciesInfo[]` table definition
- `src/data/pokemon/species_info/gen_*_families.h` — per-generation species data (split by generation)
- `include/constants/teaching_types.h`, `include/constants/egg_ids.h` — supporting enums

### Important structures and macros
- **`enum Species`** (`include/constants/species.h`): A packed enum assigning a numeric ID to every Pokémon form. Starts at `SPECIES_NONE = 0`, `SPECIES_BULBASAUR = 1`, … up to `SPECIES_STUNFISK_GALAR = 992`, then Hisuian forms (993–1008), misc forms (1009+), Mega Evolutions (e.g. `SPECIES_VENUSAUR_MEGA = 906`), Primal forms (`SPECIES_KYOGRE_PRIMAL`, `SPECIES_GROUDON_PRIMAL`), regional forms (`SPECIES_RATTATA_ALOLA`, `SPECIES_MEOWTH_GALAR`, `SPECIES_GROWLITHE_HISUI`), and cosmetic forms (Castform weather forms, Deoxys forms, Unown letters, Pikachu cosplay caps, etc.).
  - Note: "base" forms are often aliased, e.g. `SPECIES_CASTFORM = SPECIES_CASTFORM_NORMAL`, `SPECIES_DEOXYS = SPECIES_DEOXYS_NORMAL`.
- **`struct SpeciesInfo`** (`include/pokemon.h`, lines 393–526): The master per-species data record (~0xC4 bytes). It contains base stats, types, abilities, learnsets, evolution pointers, form-change tables, sprite pointers, Pokédex text, and many flag bitfields (isMegaEvolution, isAlolanForm, isGigantamax, etc.).
- **`extern const struct SpeciesInfo gSpeciesInfo[];`** (`include/pokemon.h` line 748): The global lookup table indexed by `enum Species`.
- **Macros** in `src/data/pokemon/species_info.h`: `EVOLUTION(...)`, `CONDITIONS(...)`, `MON_TYPES(...)`, `MON_EGG_GROUPS(...)`, `OVERWORLD(...)`, `SHADOW(...)`, `FOOTPRINT(...)`, `PERCENT_FEMALE(...)`.

### How the files connect
`speed species.h` defines the numeric IDs → `pokemon.h` defines the `struct SpeciesInfo` shape and declares `gSpeciesInfo[]` → `species_info.h` defines the table, starting with `[SPECIES_NONE] = {0}` and then `#include`-ing `species_info/gen_1_families.h` through `gen_9_families.h`, each of which supplies designated-initializer entries like `[SPECIES_BULBASAUR] = { .baseHP = 45, ... }`. The table is indexed throughout the game via `gSpeciesInfo[species]`.

---

## 2. Where Base Stats, Types, Abilities, and Growth Rates Are Stored

### Relevant file paths
- `include/pokemon.h` — `struct SpeciesInfo` field layout (the "where")
- `src/data/pokemon/species_info.h` + `src/data/pokemon/species_info/gen_*_families.h` — actual values (the "data")
- `include/constants/pokemon.h` — `enum Type`, `enum EggGroup`, `enum GrowthRate`, `enum Stat`, `enum DamageCategory`
- `include/constants/abilities.h` — `enum Ability`
- `include/constants/pokemon.h` — nature defines (`NATURE_HARDY`, etc.)

### Important structures
From `include/pokemon.h` (`struct SpeciesInfo`), the relevant fields are:

| Field | Meaning |
|-------|---------|
| `baseHP`, `baseAttack`, `baseDefense`, `baseSpeed`, `baseSpAttack`, `baseSpDefense` | Base stats (`u8`) |
| `types[2]` | `enum Type` primary/secondary type |
| `catchRate`, `forceTeraType`, `expYield` | Catch rate, forced Tera type, EXP yield |
| `evYield_HP` … `evYield_SpDefense` | EV yield bitfields (2 bits each) |
| `itemCommon`, `itemRare` | Held items (common / rare) |
| `genderRatio`, `eggCycles`, `friendship`, `growthRate` | Breeding / growth data |
| `eggGroups[EGG_GROUPS_PER_MON]` | Two `enum EggGroup` slots |
| `abilities[NUM_ABILITY_SLOTS]` | 3 `enum Ability` slots (2 normal + 1 hidden) |
| `safariZoneFleeRate` | Safari flee rate |
| `categoryName[13]`, `speciesName[…]` | Pokédex category and name |
| `cryId`, `natDexNum`, `height`, `weight`, `description` | Pokédex entry data |

### Important enums
- **`enum Type`** (`include/constants/pokemon.h`, lines 5–29): `TYPE_NONE = 0`, `TYPE_NORMAL = 1`, … `TYPE_FAIRY = 19`, `TYPE_STELLAR = 20`, `NUMBER_OF_MON_TYPES`.
- **`enum Ability`** (`include/constants/abilities.h`): `ABILITY_NONE = 0`, `ABILITY_STENCH = 1`, …, grouped by generation with `ABILITIES_COUNT_GEN3`…`ABILITIES_COUNT_GEN9` markers and `ABILITIES_COUNT = ABILITIES_COUNT_GEN9`.
- **`enum GrowthRate`** (`include/constants/pokemon.h`, lines 245–253): `GROWTH_MEDIUM_FAST`, `GROWTH_ERRATIC`, `GROWTH_FLUCTUATING`, `GROWTH_MEDIUM_SLOW`, `GROWTH_FAST`, `GROWTH_SLOW`.
- **`enum EggGroup`** (`include/constants/pokemon.h`, lines 32–50): `EGG_GROUP_NONE`, `EGG_GROUP_MONSTER`, …, `EGG_GROUP_NO_EGGS_DISCOVERED`. `EGG_GROUPS_PER_MON` is 2.
- **`enum Stat`** (`include/constants/pokemon.h`, lines 86–97): `STAT_HP`, `STAT_ATK`, `STAT_DEF`, `STAT_SPEED`, `STAT_SPATK`, `STAT_SPDEF`, `NUM_STATS`, plus battle-only `STAT_ACC`, `STAT_EVASION`.

### Accessor functions (`include/pokemon.h`, lines 842–856)
`GetSpeciesType(species, slot)`, `GetSpeciesAbility(species, slot)`, `GetSpeciesBaseHP/Attack/Defense/SpAttack/SpDefense/Speed(species)`, `GetSpeciesBaseStat(species, statIndex)`, `GetSpeciesBaseStatTotal(species)`.

### How the files connect
Constants define valid values (`include/constants/*`) → `struct SpeciesInfo` declares fields of those enum types (`include/pokemon.h`) → `gen_*_families.h` files fill in concrete values per species → `gSpeciesInfo[]` is indexed by `enum Species` everywhere the game needs a species' base data.

---

## 3. How Pokémon Moves and Their Effects Are Implemented

### Relevant file paths
- `include/constants/moves.h` — `enum Move` ID list (grouped by generation)
- `include/move.h` — `struct MoveInfo`, `gMovesInfo[]`, `struct AdditionalEffect`, `struct BattleMoveEffect`
- `src/data/battle_moves.h` — the `gMovesInfo[]` move data table
- `src/data/battle_move_effects.h` — `gBattleMoveEffects[]` table
- `include/constants/battle_move_effects.h` — `enum BattleMoveEffects` (EFFECT_*)
- `data/battle_anim_scripts.s` — per-move battle animation scripts
- `src/battle_script_commands.c` — battle script command interpreter

### Important structures
**`struct MoveInfo`** (`include/move.h`, lines 126–259): One record per move. Fields include:
- `name`, `description` — text pointers
- `effect:16` — `enum BattleMoveEffects` (the primary effect)
- `type:5`, `category:2` (`enum DamageCategory`: Physical/Special/Status)
- `power:9`, `accuracy:7`, `target:9`, `pp`
- `zMove.effect` / `zMove.powerOverride`
- `priority:4`, `strikeCount:4`, `multiHit`, `explosion`, critical-hit flags
- Dozens of `bool32` flags: `makesContact`, `ignoresProtect`, `punchingMove`, `bitingMove`, `soundMove`, `powderMove`, `danceMove`, `windMove`, `slicingMove`, `healingMove`, `gravityBanned`, `mirrorMoveBanned`, `skyBattleBanned`, etc.
- `argument` — a 4-byte union reinterpreted per effect (two-turn attack data, species power override, terrain boost, pledge combos, fixed damage, recoil %, weather, terrain, hold effect, etc.)
- `additionalEffects` — pointer to `struct AdditionalEffect` array (secondary effects with chance, stat changes, etc.)
- `contestEffect`, `contestCategory`, `battleAnimScript` — contest data and animation script name

**`struct AdditionalEffect`** (`include/move.h`, lines 52–87): `moveEffect`, chance, stat deltas, and a union `argument` (absorb %, stat field, type, etc.).

**`struct BattleMoveEffect`** (`include/move.h`, lines 19–28): Battle TV score, factory style, flags like `twoTurnEffect`, `semiInvulnerableEffect`, `usesProtectCounter`.

### Important enums
- **`enum Move`** (`include/constants/moves.h`): `MOVE_NONE = 0`, `MOVE_POUND = 1`, … organized `MOVES_COUNT_GEN1` … `MOVES_COUNT_GEN9`, plus Z-moves (`FIRST_Z_MOVE`) and Max moves (`FIRST_MAX_MOVE`). `MOVES_COUNT_ALL = MOVES_COUNT_DYNAMAX`.
- **`enum DamageCategory`** (`include/constants/pokemon.h`, lines 236–242): `DAMAGE_CATEGORY_NONE`, `PHYSICAL`, `SPECIAL`, `STATUS`.
- **`enum BattleMoveEffects`** (`include/constants/battle_move_effects.h`): `EFFECT_PLACEHOLDER`, `EFFECT_HIT`, `EFFECT_SLEEP`, `EFFECT_POISON`, `EFFECT_BURN`, `EFFECT_PARALYZE`, `EFFECT_EXPLOSION`, `EFFECT_DREAM_EATER`, `EFFECT_SKY_ATTACK`, `EFFECT_TWO_TURNS_ATTACK`, `EFFECT_SEMI_INVULNERABLE`, etc.

### How move effects work at runtime
Each move's `effect` field indexes `gBattleMoveEffects[]`. The battle engine (`src/battle_script_commands.c`, `src/battle_set_effect.c`, `src/battle_move_resolution.c`, etc.) switches on the effect to run damage calculation, status application, two-turn setup, recoil, weather/terrain setting, etc. `additionalEffects` handles secondary chances (e.g. Flamethrower's burn chance). `battleAnimScript` points into `data/battle_anim_scripts.s` for the visual.

### How the files connect
`moves.h` gives each move an ID → `move.h` declares `struct MoveInfo` and `gMovesInfo[]` → `battle_moves.h` fills the table with concrete values → battle code reads `gMovesInfo[moveId]` via inline accessors (`GetMoveType`, `GetMovePower`, `GetMoveEffect`, `GetMoveAnimationScript`) → `battle_anim_scripts.s` plays the animation.

---

## 4. How Evolution Methods and Evolution Data Work

### Relevant file paths
- `include/constants/pokemon.h` — `enum EvolutionMethods`, `enum EvolutionConditions`, `enum EvolutionMode`, `enum EvoState`, `EVOLUTIONS_END`
- `include/pokemon.h` — `struct Evolution`, `struct EvolutionParam`, `struct EvolutionParam` usage, `gSpeciesInfo[].evolutions`
- `src/data/pokemon/species_info.h` — `EVOLUTION()` and `CONDITIONS()` macros
- `src/data/pokemon/species_info/gen_*_families.h` — per-species evolution arrays
- `src/pokemon.c` — `GetEvolutionTargetSpecies()`, `DoesMonMeetAdditionalConditions()`, `TryIncrementMonLevel()`
- `src/evolution_scene.c`, `src/evolution_graphics.c` — evolution cutscene and graphics

### Important structures
**`struct Evolution`** (`include/pokemon.h`, lines 385–391):
```c
struct Evolution {
    u16 method;          // enum EvolutionMethods (EVO_LEVEL, EVO_TRADE, EVO_ITEM, EVO_SCRIPT_TRIGGER, etc.)
    u16 param;           // method-specific argument (level, item ID, etc.)
    enum Species targetSpecies;
    const struct EvolutionParam *params; // optional additional conditions
};
```
**`struct EvolutionParam`** (`include/pokemon.h`, lines 377–383): `{ u16 condition; u16 arg1; u16 arg2; u16 arg3; }` — used for multi-condition evolutions (e.g. level + hold item + time of day).

### Important enums
- **`enum EvolutionMethods`** (`include/constants/pokemon.h`, lines 324–335): `EVO_NONE`, `EVO_LEVEL`, `EVO_TRADE`, `EVO_ITEM`, `EVO_SPLIT_FROM_EVO`, `EVO_SCRIPT_TRIGGER`, `EVO_LEVEL_BATTLE_ONLY`, `EVO_BATTLE_END`, `EVO_SPIN`.
- **`enum EvolutionConditions`** (`include/constants/pokemon.h`, lines 274–322): `IF_GENDER`, `IF_TIME`, `IF_MIN_FRIENDSHIP`, `IF_ATK_GT_DEF`, `IF_HOLD_ITEM`, `IF_PID_UPPER_MODULO_10_*`, `IF_MIN_BEAUTY`, `IF_SPECIES_IN_PARTY`, `IF_IN_MAP`, `IF_KNOWS_MOVE`, `IF_TYPE_IN_PARTY`, `IF_WEATHER`, `IF_NATURE`, `IF_REGION`, `IF_NOT_REGION`, … up to `CONDITIONS_END`. These power the modern conditional evolution system.
- **`enum EvolutionMode`** (`include/constants/pokemon.h`, lines 337–347): `EVO_MODE_NORMAL`, `EVO_MODE_TRADE`, `EVO_MODE_ITEM_USE`, `EVO_MODE_ITEM_CHECK`, `EVO_MODE_BATTLE_SPECIAL`, `EVO_MODE_OVERWORLD_SPECIAL`, `EVO_MODE_SCRIPT_TRIGGER`, `EVO_MODE_BATTLE_ONLY`, `EVO_MODE_OVERWORLD_SPIN_EVO_CHECK`.
- **`enum EvoState`** (`include/constants/pokemon.h`, lines 362–365): `CHECK_EVO`, `DO_EVO`.

### Macros (`src/data/pokemon/species_info.h`)
- `EVOLUTION(...) { __VA_ARGS__, { EVOLUTIONS_END }, }` — builds a `const struct Evolution[]` terminated by `EVOLUTIONS_END (0xFFFF)`.
- `CONDITIONS(...) ((const struct EvolutionParam[]) { __VA_ARGS__, {CONDITIONS_END} })` — builds optional condition arrays.

### How evolution is triggered
1. `TryIncrementMonLevel()` (in `src/pokemon.c`) is called when a Pokémon gains a level.
2. It calls `GetEvolutionTargetSpecies()` which scans `gSpeciesInfo[species].evolutions`, matches `EVO_LEVEL` with param ≤ current level, and checks `DoesMonMeetAdditionalConditions()` against the `EvolutionParam` conditions (friendship, held item, time, map, nature, region, etc.).
3. If a target is found, the evolution scene (`src/evolution_scene.c`) plays, then the species is changed via `EvolutionRenameMon()` and stats are recalculated.
4. Item/trade/overworld evolutions are handled through their respective `EVO_MODE_*` paths in `src/pokemon.c` and item-use code (`src/item_use.c`, `ExecuteTableBasedItemEffect`).

### How the files connect
`speed pokemon.h` defines `struct Evolution`/`struct EvolutionParam` → `constants/pokemon.h` defines the `EVO_*` method and `IF_*` condition enums → `species_info.h` provides the `EVOLUTION()`/`CONDITIONS()` macros → `gen_*_families.h` write per-species evolution arrays → `gSpeciesInfo[species].evolutions` is read by `GetEvolutionTargetSpecies()` in `pokemon.c` → `evolution_scene.c`/`evolution_graphics.c` handle the cutscene.

---

## 5. How Pokémon Sprites and Front/Back Animations Are Organized

### Relevant file paths
- `src/data/graphics/pokemon.h` — links graphic assets via `INCGFX_*` macros
- `include/pokemon.h` — graphics fields in `struct SpeciesInfo`
- `graphics/pokemon/<species>/` — source PNGs and palettes
- `src/pokemon.c`, `src/pokemon_animation.c`, `src/pokemon_sprite_visualizer.c` — sprite loading/animation code
- `include/sprite.h` — `struct SpriteTemplate`, `struct SpriteFrameImage`

### Graphics fields in `struct SpeciesInfo` (`include/pokemon.h`, lines 435–469)
| Field | Purpose |
|-------|---------|
| `frontPic` / `backPic` | `const u32 *` 64×64 front/back sprite |
| `palette` / `shinyPalette` | `const u16 *` palettes |
| `frontPicFemale` / `backPicFemale` / `paletteFemale` / `shinyPaletteFemale` | gender-difference sprites (if `P_GENDER_DIFFERENCES`) |
| `iconSprite` / `iconSpriteFemale` | menu/icon sprite |
| `frontAnimFrames` / `frontAnimId` | front sprite animation table + ID |
| `backAnimId` | back sprite animation ID |
| `frontPicSize` / `frontPicYOffset` / `backPicSize` / `backPicYOffset` | sprite positioning within the 64×64 frame |
| `iconPalIndex` | icon palette index |
| `enemyMonElevation` | how high the sprite floats in battle |
| `enemyShadowXOffset` / `enemyShadowYOffset` / `enemyShadowSize` / `suppressEnemyShadow` | shadow placement |

### Asset organization (`src/data/graphics/pokemon.h`)
Each species has a directory under `graphics/pokemon/<species>/` containing (guarded by config flags like `P_FAMILY_*`, `P_MEGA_EVOLUTIONS`, `P_GIGANTAMAX_FORMS`, `P_GBA_STYLE_SPECIES_GFX`, `P_GENDER_DIFFERENCES`, `OW_POKEMON_OBJECT_EVENTS`):
- `anim_front.png` → `gMonFrontPic_<Species>` (`.4bpp.smol`)
- `back.png` → `gMonBackPic_<Species>`
- `normal.pal` / `shiny.pal` → palettes (`.gbapal`)
- `icon.png` → `gMonIcon_<Species>` (`.4bpp.rlfast`)
- `footprint.png` → `gMonFootprint_<Species>` (if `P_FOOTPRINTS`)
- `overworld.png` → `gObjectEventPic_<Species>` (if `OW_POKEMON_OBJECT_EVENTS`)
- `mega/`, `gmax/`, `<form>/` subdirectories for alternate forms

`INCGFX_U32`, `INCGFX_U16`, `INCGFX_U8`, `INCGFX_COMP` are macros that incbin the processed graphics at build time.

### Animation data
Front/back animation frames are defined in `src/data/pokemon/species_info/shared_front_pic_anims.h` (included by `species_info.h`) and referenced via `frontAnimIds` like `ANIM_V_SQUISH_AND_BOUNCE`, `ANIM_H_SLIDE_WOBBLE`, etc. Back animations use `BACK_ANIM_*`. The actual sprite animation system lives in `src/pokemon_animation.c` and `src/sprite.c`.

### How the files connect
`graphics/pokemon/<species>/` source files → `src/data/graphics/pokemon.h` (incbin → `gMonFrontPic_<Species>` etc.) → `struct SpeciesInfo` fields (frontPic, palette, frontAnimId, …) → `pokemon.c`/`pokemon_animation.c` load and animate them in battle, summary screen, party menu, and overworld.

---

## 6. How Mega Evolution and Regional Forms Are Implemented

### Relevant file paths
- `include/constants/species.h` — form-specific `SPECIES_*` IDs (`*_MEGA`, `*_ALOLA`, `*_GALAR`, `*_HISUI`, `*_PRIMAL`, etc.)
- `include/constants/regions.h` — `enum Region` (`REGION_KANTO`, `REGION_HOENN`, `REGION_ALOLA`, `REGION_GALAR`, `REGION_HISUI`, `REGION_PALDEA`, …)
- `include/constants/form_change_types.h` — `enum FormChanges` (form-change methods)
- `include/pokemon.h` — `struct SpeciesInfo` flags, `struct FormChange`, `struct FormChangeContext`, `gSpeciesInfo[].formSpeciesIdTable`, `gSpeciesInfo[].formChangeTable`
- `src/pokemon.c` — `GetFormSpeciesId()`, `GetRegionalFormByRegion()`, `IsSpeciesForeignRegionalForm()`, `GetBaseSpecies()`, `TryFormChange()`
- `src/data/graphics/pokemon.h` — per-form graphics (mega/ subdirectories)

### Key concepts
**Mega Evolution:** Represented as distinct `SPECIES_*_MEGA` IDs (e.g. `SPECIES_VENUSAUR_MEGA = 906`, `SPECIES_CHARIZARD_MEGA_X = 907`, `SPECIES_RAYQUAZA_MEGA = 953`). `struct SpeciesInfo` has an `isMegaEvolution:1` flag. Mega forms have their own entries in `gSpeciesInfo[]` and their own graphics under `graphics/pokemon/<species>/mega/`. Primal Reversion similarly uses `SPECIES_KYOGRE_PRIMAL` / `SPECIES_GROUDON_PRIMAL` with `isPrimalReversion:1`.

**Regional forms:** Represented as distinct species IDs with region suffixes (`SPECIES_RATTATA_ALOLA = 956`, `SPECIES_MEOWTH_GALAR = 974`, `SPECIES_GROWLITHE_HISUI = 993`). `struct SpeciesInfo` has flags `isAlolanForm`, `isGalarianForm`, `isHisuianForm`, `isPaldeanForm`.

**`enum Region`** (`include/constants/regions.h`, lines 5–19): `REGION_NONE`, `REGION_KANTO`, `REGION_JOHTO`, `REGION_HOENN`, `REGION_SINNOH`, `REGION_UNOVA`, `REGION_KALOS`, `REGION_ALOLA`, `REGION_GALAR`, `REGION_HISUI`, `REGION_PALDEA`, `REGIONS_COUNT`.

### Form-change data structures
**`struct FormChange`** (`include/pokemon.h`, lines 647–655):
```c
struct FormChange {
    enum FormChanges method:16;  // e.g. form change type
    enum Species targetSpecies;
    u16 param1, param2, param3, param4;
};
```
**`struct FormChangeContext`** (`include/pokemon.h`, lines 657–674): carries current species, held item, ability, level, HP, tera type, moves, etc. used when evaluating form changes.

`gSpeciesInfo[].formSpeciesIdTable` (`const u16 *`) lists all form species IDs for a base species; `gSpeciesInfo[].formChangeTable` (`const struct FormChange *`) defines how to change between them.

### Key functions (`src/pokemon.c` / `include/pokemon.h`)
- `GetFormSpeciesId(speciesId, formId)` — get the species ID for a specific form
- `GetFormIdFromFormSpeciesId(formSpeciesId)` — reverse lookup
- `GetRegionalFormByRegion(species, region)` — get the regional form for a given region
- `IsSpeciesForeignRegionalForm(species, currentRegion)` — is this a regional form from another region?
- `GetBaseSpecies(species)` — strip form to get the base species
- `TryFormChange(mon, method, trainer)` / `TryBoxMonFormChange()` — attempt a form change
- `IsSpeciesMegaEvolution`, `IsSpeciesRegionalFormFromRegion`, etc. (flag checks)

### How the files connect
`speed species.h` adds form-specific IDs → `constants/pokemon.h`/`constants/form_change_types.h` define change methods → `pokemon.h` adds `formSpeciesIdTable`/`formChangeTable` to `struct SpeciesInfo` and the `is*Form` flags → `species_info.h`/`gen_*_families.h` populate them → `pokemon.c` implements `GetFormSpeciesId`/`GetRegionalFormByRegion`/`TryFormChange` → `graphics/pokemon/<species>/mega/` (etc.) provide separate sprites.

---

## 7. How Maps, Regions, and Connections Between Maps Are Structured

### Relevant file paths
- `include/constants/map_groups.h` — `MAP_*` constants (map group + number), `MAP_GROUPS_COUNT = 75`
- `include/constants/maps.h` — includes `map_groups.h`, starts the `MAP_*` enum
- `include/global.fieldmap.h` — `struct MapHeader`, `struct MapLayout`, `struct MapEvents`, `struct MapConnection`, `struct MapConnections`, `struct WarpEvent`, `struct CoordEvent`, `struct BgEvent`
- `data/maps/<Map>/` — per-map: `header.inc`, `events.inc`, `connections.inc`, `map.json`, `layout/`
- `data/layouts/<Map>/` — tilemap (`map.bin`), border, tilesets
- `include/constants/regions.h` — `enum Region` (game region, e.g. Hoenn vs Kanto)
- `include/regions.h` — `GetCurrentRegion()`, `GetRegionForSectionId()`
- `include/region_map.h` — `enum RegionMapType` (Hoenn/Kanto region map display)
- `src/overworld.c` — `Overworld_GetMapHeaderByGroupAndId()`, `gMapGroups`, warp handling
- `src/field_control_avatar.c` — `GetWarpEventAtMapPosition()`, `SetupWarp()`, `TryDoorWarp()`

### Important structures
**`struct MapHeader`** (`include/global.fieldmap.h`, lines 226–248):
```c
struct MapHeader {
    const struct MapLayout *mapLayout;   // 0x00
    const struct MapEvents *events;      // 0x04
    const u8 *mapScripts;                // 0x08
    const struct MapConnections *connections; // 0x0C
    u16 music;                           // 0x10
    u16 mapLayoutId;                     // 0x12
    u8 regionMapSectionId;               // 0x14
    u8 weather;                          // 0x15
    u8 mapType;                          // 0x16
    s8 floorNumber;                      // 0x17
    u16 nightMusic;                      // 0x18
    bool8 allowCycling:1, allowEscaping:1, allowRunning:1, showMapName:1,
         writeSpecialVarIsEffect:1, cave:1, unused:2; // 0x1A
    u8 battleType;                       // 0x1B
};
```

**`struct MapLayout`** (lines 111–123): width, height, border, map tile data, primary/secondary tilesets.

**`struct MapEvents`** (lines 200–210): counts + pointers to object events, warps, coord events, bg events.

**`struct MapConnection`** (lines 212–218): `{ u8 direction; s32 offset; u8 mapGroup; u8 mapNum; }` — defines how one map's edge connects to another map.

**`struct MapConnections`** (lines 220–224): `{ s32 count; const struct MapConnection *connections; }`.

**`struct WarpEvent`** (`global.fieldmap.h`, lines 165–172): `{ s16 x, y; u8 elevation; u8 warpId; u8 mapNum; u8 mapGroup; }` — a warp to another map.

**`struct ObjectEventTemplate`** (lines 132–163): NPC/object placement on a map (graphics, x, y, movement type, script, flag). Can be a normal event or a warp target (`targetMapNum`/`targetMapGroup`).

### Map grouping
Maps are organized into **map groups** (e.g., all of Hoenn's routes/cities, then FRLG maps, Battle Frontier, etc.), each with up to 256 maps (`MAP_GROUPS_COUNT = 75` groups). A map is addressed by `(mapGroup, mapNum)`. `include/constants/map_groups.h` defines `MAP_GROUP(XXX)` and `MAP_NUM(XXX)` macros and the `MAP_*` constants. `gMapGroups[]` (`src/overworld.c` line 116) is an array of arrays: `gMapGroups[mapGroup][mapNum]` → `const struct MapHeader *`.

### Map data files
Each map under `data/maps/<Name>/` has:
- `header.inc` — assembly for the `MapHeader` (tileset, music, weather, flags via `map_header_flags` macro in `asm/macros/map.inc`)
- `events.inc` — object events, warps, coord events, bg events
- `connections.inc` — map connections (edges to adjacent maps)
- `map.json` — human-editable source used by `tools/mapjson/` to generate the `.inc` files
- `data/layouts/<Name>/` — compiled `map.bin`, `border.bin`, tileset references

### How the files connect
`tools/mapjson/` reads `data/maps/*/map.json` → generates `data/maps/*/header.inc`, `events.inc`, `connections.inc` and `include/constants/map_groups.h` → at build time these are assembled into `struct MapHeader` objects → `gMapGroups[group][num]` (in `src/overworld.c`) provides runtime lookup by group/number → the player's current map header is `gMapHeader` (`include/global.fieldmap.h` line 452) → warps read `WarpEvent.mapGroup/mapNum` and call `Overworld_GetMapHeaderByGroupAndId()` → connections link adjacent maps for seamless movement → `GetCurrentRegion()` (in `src/regions.c`) derives `enum Region` from the map's `regionMapSectionId`.

---

## Suggested Learning Order for a Multi-Region ROM Hack

Since you're a beginner in GBA development but have programming experience, I recommend this order. Each step builds on the previous and lets you see immediate, testable results:

### Phase 1: Understand the data → code pipeline
1. **Read `docs/tutorials/how_to_new_pokemon.md`** — this walks through adding a new Pokémon end-to-end and touches nearly every system (species, stats, sprites, learnsets, evolutions). It's the best single tutorial in the repo.
2. **Add a new Pokémon** (clone an existing one like Mew or Bulbasaur): edit `include/constants/species.h`, `src/data/pokemon/species_info/gen_*_families.h`, `src/data/graphics/pokemon.h`, and drop sprites into `graphics/pokemon/<species>/`. Compile with `make` and check it appears in the Pokédex. This teaches you how data headers connect to compiled code.

### Phase 2: Core Pokémon data
3. **Study `include/pokemon.h`** (`struct SpeciesInfo`, `struct Pokemon`, `struct BoxPokemon`, `struct Evolution`, `struct FormChange`) and `include/constants/pokemon.h` (Type, Ability, GrowthRate, EvolutionMethods). These are the "schema" of the game.
4. **Study `include/constants/species.h`** and `include/constants/abilities.h` — understand how IDs are assigned.
5. **Look at `src/pokemon.c`** — especially `GetSpeciesType`, `GetSpeciesBaseStat`, `GetEvolutionTargetSpecies`, `CreateMon`, `CalculateMonStats`. This is where data becomes behavior.

### Phase 3: Moves and battle
6. **Read `docs/tutorials/how_to_new_move.md`**, then add a simple move: `include/constants/moves.h` → `src/data/battle_moves.h` → `data/battle_anim_scripts.s`.
7. **Study `include/move.h`** (`struct MoveInfo`) and `include/constants/battle_move_effects.h`. Then trace one simple move (e.g. `MOVE_TACKLE`) through `src/battle_script_commands.c` and `src/battle_set_effect.c`.

### Phase 4: Evolution and forms
8. Add a new evolution to your custom Pokémon using `EVOLUTION()` / `CONDITIONS()` macros in `gen_*_families.h`; test level-up, item, and trade triggers.
9. Add a regional form or Mega Evolution: create the `SPECIES_*_ALOLA`/`*_MEGA` ID, fill its `SpeciesInfo`, set the `is*Form` flag, add `formSpeciesIdTable`/`formChangeTable`, and provide mega/ graphics. This teaches the form system used across regions.

### Phase 5: Maps and regions (multi-region foundation)
10. **Study `include/global.fieldmap.h`** (`struct MapHeader`, `struct MapLayout`, `struct MapEvents`, `struct MapConnection`, `struct WarpEvent`) and `include/constants/map_groups.h` / `include/constants/maps.h`.
11. **Read `src/overworld.c`** (`Overworld_GetMapHeaderByGroupAndId`, `gMapGroups`, warp handling) and `src/field_control_avatar.c` (warp execution).
12. **Add a new map**: copy an existing `data/maps/` folder, edit `map.json`, regenerate with the mapjson tool, add a `MAP_*` constant, and create a warp to it from an existing map.
13. **Add a new region**: add a `REGION_*` to `include/constants/regions.h`, assign map sections via `include/constants/region_map_sections.h`, and ensure `GetCurrentRegion()` / `GetRegionForSectionId()` (in `src/regions.c`) recognize your new maps. This is what lets you gate regional forms and events by region.
14. **Connect two maps**: add entries to `connections.inc` on both sides (`struct MapConnection` with direction/offset/mapGroup/mapNum) so walking off one edge loads the other map seamlessly.

### Phase 6: Polish and expansion
15. **Overworld wild encounters** (`include/wild_encounter.h`, `src/wild_encounter.c`) — populate your new region with Pokémon.
16. **Trainers and parties** (`src/data/trainers.party`, `include/constants/trainers.h`, `include/constants/opponents/`).
17. **Region map / fly destinations** (`src/region_map.c`, `include/region_map.h`).

### Key config files to know
- `include/config_changes.h` and `include/config/` — feature flags (e.g. `P_MEGA_EVOLUTIONS`, `P_GIGANTAMAX_FORMS`, `OW_POKEMON_OBJECT_EVENTS`, `P_GENDER_DIFFERENCES`) that change what data structures and code paths are active.
- `Makefile` / `make` — the build system; run `make` to compile, `make clean` to reset.

### Final tip
This codebase is heavily **data-driven**: almost everything (species, moves, maps, evolutions, forms) is declared in tables of structs, and the C code is generic logic that indexes into those tables by enum ID. When adding content, your job is usually to (1) add an ID to a constants enum, (2) fill in a struct table entry, and (3) provide any assets (graphics/scripts). The `docs/tutorials/` folder is your best friend — start there before diving into raw C.