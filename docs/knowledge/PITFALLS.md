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