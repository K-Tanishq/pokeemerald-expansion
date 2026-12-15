# Pitfalls

Traps that already cost us time. Format: **symptom → cause → rule**. Add an entry only when the lesson can be reused. Keep it short.

## Build and tooling

### Level scaling did nothing
**Symptom:** scaled trainers kept their old level. Tests still passed the field write.
**Cause:** `EvilEncounter_ScaleParty` set `MON_DATA_LEVEL` and then called `CalculateMonStats`, which derives the level from experience and wrote the old level back.
**Rule:** set `MON_DATA_EXP` from `gExperienceTables` for the target level, then call `CalculateMonStats`.

### New `special` broke assembly
**Symptom:** `asm/macros/event.inc:299: Error: non-constant expression in ".if"`.
**Cause:** the script used a `special` with no entry in the special table.
**Rule:** every new `special` needs a `def_special` line in `data/specials.inc`.

### A party file edit swallowed the previous party
**Symptom:** the rival partner party contained Aggron.
**Cause:** the new entry had no `=== NAME ===` header, so it was appended to the party above it.
**Rule:** check the generated `src/data/battle_partners.h` party sizes after editing `src/data/battle_partners.party`.

### `make check` looked green when tests failed
**Symptom:** exit code 0 with failing tests.
**Cause:** the check target does not fail on test failure.
**Rule:** read `/tmp/test.log` for `Tests PASSED/FAILED` and `EXPECT_EQ(...) failed`.

### A test assertion read backwards
**Symptom:** `EXPECT_EQ(0, 1)` gave a confusing message.
**Cause:** `EXPECT_EQ` prints its arguments in call order.
**Rule:** put the expected value first when you read the failure.

### Builds and git fail from Git Bash
**Symptom:** no Linux toolchain; `git` reports "dubious ownership".
**Cause:** the repo is reached over the `\\wsl.localhost` UNC path.
**Rule:** run `make` and `git` through `wsl.exe -d FedoraLinux-45 -- bash -lc '...'`.

### Long builds get cut
**Symptom:** a SYNC call returns near 295 s with no result.
**Cause:** the full test ROM build takes 15+ minutes.
**Rule:** start it as a background job and poll. Do not wrap it in a SYNC call.

### Nested shell quoting breaks
**Symptom:** bash syntax error inside `wsl.exe ... bash -lc '...'`.
**Cause:** `$(seq …)` and `awk` inside the nested quotes.
**Rule:** keep nested commands simple, or write a script file and run the file.

## Scripts and events

### Multi battle loss skipped the scene loss code
**Symptom:** the loss branch never ran in a partner battle.
**Cause:** `CB2_EndSpecialTrainerBattle` returns to the field without a whiteout; `StorySys_HandleBattleLoss` is not called.
**Rule:** clear `B_FLAG_NO_WHITEOUT` in the loss branch yourself and record the state there.

### Win test never matched
**Symptom:** the win branch did not run after a multi battle.
**Cause:** scripts cannot test `B_OUTCOME_WON`.
**Rule:** test `VAR_RESULT == 1`.

### Party selection screen never appeared
**Symptom:** `multi_2_vs_1` used the first three party members silently.
**Cause:** `IsPlayerMultiPartyFullTeam()` returns TRUE when nothing is selected.
**Rule:** expect no party screen unless the selection is set up explicitly.

### State in a battle flag vanished
**Symptom:** story state reset after a whiteout.
**Cause:** `B_RESET_FLAGS_VARS_AFTER_WHITEOUT` is `TRUE`.
**Rule:** persistent story state belongs in a save struct, never in battle flags or vars.

## Save data

### Save blocks are full
**Symptom:** no room for a new persistent field.
**Cause:** both `SaveBlock1` and `SaveBlock2` fillers are already consumed.
**Rule:** new fields need a repack or an explicit format break. The `STATIC_ASSERT`s on `FREE_EXTRA_SEEN_FLAGS_*` exist to catch an accidental flip.

### ELF symbol size looked wrong
**Symptom:** `gSaveblock1` size differed from `sizeof(struct SaveBlock1)`.
**Cause:** the symbols are `struct SaveBlock1ASLR`, the real struct plus the 128-byte anti-reordering guard.
**Rule:** compare the ROM header sizes, not the ELF symbol sizes.

## Build

### Linker error after a cancelled build
**Symptom:** `undefined reference` to a function that exists in `src/`.
**Cause:** a cancelled `make` left a 0-byte `.o` file, and its newer timestamp made later builds treat it as current.
**Rule:** after a cancelled long build, run `find build -name "*.o" -size 0` and delete the matches before the next build.

## Process

### Repeated fixes on one assumption
**Symptom:** two or three fixes fail the same check.
**Rule:** write the shared premise down and test it directly before another fix. See `attack-the-premise` in `/debug-rom`.


### A new layout was missing from the ROM
**Symptom:** `undefined reference to <map>_Layout` after adding a layout to `layouts.json`.
**Cause:** `mapjson layouts emerald` skips every layout whose `layout_version` is not
`emerald`; an `frlg` layout is never generated for this build.
**Rule:** a new layout for this ROM must use `layout_version: emerald` and an Emerald
tileset pair.

### NPCs walked over trees on a retried scene
**Symptom:** the DEVON researcher appeared on top of the tree tiles after a loss and retry.
**Cause:** the coord trigger re-ran the scene, but the grunt and researcher kept the tiles
the previous scene left them on; the approach and exit movements then crossed the
impassable tree column west of the path.
**Rule:** a re-enterable scene must respawn or reposition every actor at its start, and its
exit path must stay on walkable tiles.

### A test hung on `msgbox`
**Symptom:** the test suite never finishes after calling a debug script from
`RunScriptImmediately`.
**Cause:** `RunScriptImmediately` runs commands in a tight loop with no input. A `msgbox`
waits for A/B forever, so the loop never returns.
**Rule:** never execute a message-bearing script from a test. Split the logic into a
message-free subroutine (`clearflag`/`setflag`/`return`) and call that; verify the
message wrapper with `Script_HasNoEffect` instead.

### A 10th Start Menu entry falls off screen
**Symptom:** adding one more entry to the normal Start Menu pushes the last row below the
240x160 screen.
**Cause:** the Start Menu was built for at most 9 entries: `sCurrentStartMenuActions` holds
9 items, `AddStartMenuWindow()` is `numActions*2+2` rows tall, and rows are printed at
`(index << 4) + 9` with 16-pixel spacing.
**Rule:** a Start Menu with 10 entries needs the larger action array and 15-pixel rows
starting at top 1; keep the old spacing for menus with 9 or fewer entries.

### Start Menu label clipped on the right
**Symptom:** `DNA SAMPLES` appears as `DNA SAMP` with part of the last letter.
**Cause:** the Start Menu window is 7 tiles (56 px) wide; the text starts at x=8 after
the cursor column, so only 48 px is usable. `DNA SAMPLES` needs about 65 px.
**Rule:** check `GetStringWidth` against the window width minus the item x position
before adding a Start Menu label. A 10-tile window with left 19 keeps the same right
edge; use it only when the longer label is in the menu.

### A monster icon sprite left its palette allocated
**Symptom:** after opening and closing an icon view, other menus can lose a sprite palette.
**Cause:** `FreeAndDestroyMonIconSprite` only destroys the sprite; the icon palette loaded
by `LoadMonIconPalette` / `LoadMonIconPalettePersonality` stays allocated until freed.
**Rule:** load only the palette needed for the visible icon, and call `FreeMonIconPalettes`
when the view closes, after destroying the icon sprite.
