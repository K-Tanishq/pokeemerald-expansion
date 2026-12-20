## Save data

### A test helper can hit the override-TRAINER path
**Symptom:** `EXPECT_EQ` on `trainer->gender`, `.encounterMusic` and `.partySize` failed with "typeof applied to a bit-field" in Phase D tests, and calling `GetTrainerStructFromId(TRAINER_PARTNER(PARTNER_NONE))` asserted "invalid trainer".
**Cause:** `struct Trainer` stores several fields as bit-fields, and `EXPECT_EQ` uses `typeof` on its argument; calling `GetTrainerStructFromId` on `TRAINER_PARTNER(PARTNER_NONE)` hits the base `gTrainers` path instead of `gBattlePartners` and is rejected by `SanitizeTrainerId`.
**Rule:** in automated tests, cast bit-field fields to `u32` before asserting them, and do not call `GetTrainerStructFromId` on `TRAINER_PARTNER(PARTNER_NONE)`; compare `gBattlePartners[DIFFICULTY_NORMAL][PARTNER_NONE]` or `RivalTrainer_GetOverlay(TRAINER_PARTNER(PARTNER_NONE))` instead.

### A marker-gated overlay must trust the Phase B API, not a second flag read
**Symptom:** compiling the new `src/rival_trainer.o` under `BUILD=firered` errored with "FLAG_SYSTEM_NEW_SINNOH undeclared".
**Cause:** `FLAG_SYSTEM_NEW_SINNOH` is an Emerald-only flag, so reading it directly made the shared overlay fail to compile in FireRed even though the overlay is correct there because `StarterOwnership_IsNewSystem()` returns false.
**Rule:** when an overlay gates on "new-system", use the Phase B ownership predicate (`StarterOwnership_IsNewSystem()`) instead of re-reading the marker flag directly, so the same source compiles for both Emerald and FireRed.