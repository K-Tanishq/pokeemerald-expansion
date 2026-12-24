## Save data

### A test helper can hit the override-TRAINER path
**Symptom:** `EXPECT_EQ` on `trainer->gender`, `.encounterMusic` and `.partySize` failed with "typeof applied to a bit-field" in Phase D tests, and calling `GetTrainerStructFromId(TRAINER_PARTNER(PARTNER_NONE))` asserted "invalid trainer".
**Cause:** `struct Trainer` stores several fields as bit-fields, and `EXPECT_EQ` uses `typeof` on its argument; calling `GetTrainerStructFromId` on `TRAINER_PARTNER(PARTNER_NONE)` hits the base `gTrainers` path instead of `gBattlePartners` and is rejected by `SanitizeTrainerId`.
**Rule:** in automated tests, cast bit-field fields to `u32` before asserting them, and do not call `GetTrainerStructFromId` on `TRAINER_PARTNER(PARTNER_NONE)`; compare `gBattlePartners[DIFFICULTY_NORMAL][PARTNER_NONE]` or `RivalTrainer_GetOverlay(TRAINER_PARTNER(PARTNER_NONE))` instead.

### A marker-gated overlay must trust the Phase B API, not a second flag read
**Symptom:** compiling the new `src/rival_trainer.o` under `BUILD=firered` errored with "FLAG_SYSTEM_NEW_SINNOH undeclared".
**Cause:** `FLAG_SYSTEM_NEW_SINNOH` is an Emerald-only flag, so reading it directly made the shared overlay fail to compile in FireRed even though the overlay is correct there because `StarterOwnership_IsNewSystem()` returns false.
**Rule:** when an overlay gates on "new-system", use the Phase B ownership predicate (`StarterOwnership_IsNewSystem()`) instead of re-reading the marker flag directly, so the same source compiles for both Emerald and FireRed.

### FRLG SaveBlock1 is larger than Emerald's; keep separate exact size assertions
**Symptom:** the full FireRed/LeafGreen build stopped at `STATIC_ASSERT(sizeof(struct SaveBlock1) == 0x3CD0, DnaSamplesSaveBlock1Size)` in `src/dna_samples.c`.
**Cause:** FRLG `SaveBlock1` includes `rivalName`, `route5DayCareMon`, and Trainer Tower fields guarded by `IS_FRLG` in `include/global.h`, so its size is `0x3D8C`; Emerald is `0x3CD0`. `SaveBlock2` is `0xF2C` in both.
**Rule:** use `#if IS_FRLG` with a separate exact assertion (`0x3D8C` for FRLG, `0x3CD0` otherwise). Do not weaken or remove the assertion.

### Shared Emerald script data still links in FRLG builds
**Symptom:** the full FRLG link failed with undefined references to Emerald-only flags from `data/event_scripts.o`, and `src/story_systems.c` failed to compile on `VAR_STORY_ACTIVE_ENCOUNTER`.
**Cause:** FRLG links the shared processed event scripts and story objects even though Hoenn maps do not run there; `flags_frlg.h` and `vars_frlg.h` do not define all Emerald-only symbols.
**Rule:** map Emerald-only flags referenced by shared scripts to `0` in `include/constants/flags_frlg.h`, and guard Emerald-only variable mirror code with `#if !IS_FRLG`. Keep FRLG flag/variable tables and save layouts unchanged.

### Test trainer IDs need a matching fixture in `test/battle/trainer_control.party`
**Symptom:** third-trainer tests read wrong party data for IDs 855–860 while the production build was correct.
**Cause:** the test runner builds its own `gTrainers` from `test/battle/trainer_control.party`, not from `src/data/trainers.h`.
**Rule:** when adding production trainer IDs that tests inspect, add matching fixture entries to `test/battle/trainer_control.party` (and `partner_control.party` for partners).

### Do not fold relic ownership into the single-line starter getter
**Symptom:** Making `StarterOwnership_GetOwnedLine()` consider relics would give rival and third-trainer counter-starter code ambiguous choices when the player owns multiple relics.
**Cause:** `GetOwnedLine()` describes the one Sinnoh starter selected with `VAR_STARTER_MON`; relic ownership is a set of lines and can be simultaneous.
**Rule:** query relic-aware ownership with `StarterOwnership_OwnsLine()` or `StarterOwnership_IsOwnedSpecies()`. Keep `GetOwnedLine()` for selected-starter consumers such as rival and third-trainer counter selection.

### Building another version can truncate `src/data/heal_locations.json` under parallel `mapjson`
**Symptom:** A full version build failed in `jsonproc` with `parse error at line 289 ... unexpected end of input`; `src/data/heal_locations.json` had shrunk by 66 lines.
**Cause:** `map_data_rules.mk` invokes the multi-target `mapjson groups` recipe twice in parallel, and its `clean_heal_locations` read/write can truncate the source JSON.
**Rule:** FireRed and LeafGreen build targets are removed; build only Emerald with `make`. If another version build is ever reintroduced, run `make MAP_VERSION=<version> -j1 generated` serially before parallel version builds, and restore a corrupted tracked `src/data/heal_locations.json` from Git.

### Test links discard `.data` from `src/*.o` objects
**Symptom:** `pokeemerald-test.elf` link failed with `.data referenced in section .text of src/phase_e_test_suite.o: defined in discarded section .data`.
**Cause:** `ld_script_test.ld` includes `src/*.o(.rodata*)` but not plain `.data`; one mutable `static u8` in the source file created a one-byte `.data` section.
**Rule:** in shared source files linked into the test ROM, use `EWRAM_DATA` for mutable statics or derive transient state from existing variables; keep constants `const` so they go to `.rodata`.

## Map transitions

### A stale debug warp onto water starts the map while surfing
**Symptom:** Entering Lilycove from a Phase E debug warp looked wrong: the player stopped surfing after a few tiles and appeared to walk on water.
**Cause:** The Phase E debug warps still used the old water coordinate `(22,37)`. Warping onto ocean water starts the map with the surfing avatar, and vanilla Lilycove's east shallow-water beach (`MB_SHALLOW_WATER`, elevation 3) makes the engine dismount when the elevation no longer matches the surfing elevation 1.
**Rule:** Put debug warps on the same walkable elevation and tile type as the intended approach, next to the target NPC, and verify coordinates against `map.json` and the layout metatile behaviours. Do not treat a vanilla elevation mismatch as a regression from your changes.

## Scripts

### The new-game house intro runs before the new-system marker exists
**Symptom:** The Phase E mother debug test showed the new-system line, but normal new-game play still showed the legacy house scene.
**Cause:** `LittlerootTown_*House_*` runs before Route 101 sets `FLAG_SYSTEM_NEW_SINNOH`; the debug setup set the marker manually, so no production path selected the new-system scene before the starter.
**Rule:** For Littleroot house scenes use `ThirdTrainer_IsHouseSceneNewSystem()` (marker set, or no `FLAG_SYS_POKEMON_GET` and empty party before a starter) and branch scripts through `ThirdTrainer_GetHouseSceneMode`; do not gate normal pre-starter dialogue only on the starter-selection marker.