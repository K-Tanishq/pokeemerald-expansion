# Change log

Append-only. Newest entry at the bottom. One entry per landed change, newest facts only.
Format: `## [YYYY-MM-DD] type | title`, then 2–4 lines: what changed, files, check result.
`type` is one of `feature`, `fix`, `docs`, `tooling`, `refactor`.

Do not put status here. Status lives in `TODO.md`.

---

## [2026-12-09] feature | Rival partner and assisted encounter

Added `PARTNER_RIVAL` and its party, and made the Petalburg Woods solo-loss retry run a
2-vs-1 battle with the rival, paying the `EVIL_OUTCOME_ASSISTED` Renown row.
Files: `include/constants/battle_partner.h`, `src/data/battle_partners.party`,
`data/maps/PetalburgWoods/scripts.inc`, `src/story_systems.c`, `data/specials.inc`,
`data/scripts/debug.inc`, `src/debug.c`, `test/story_systems.c`.
Check: `make -j8` exit 0; `make check TESTS="Story systems"` 23/23 pass. Not viewed in mGBA.

## [2026-12-11] tooling | Freebuff skills and knowledge layer

Made `AGENTS.md` the single instruction file: added the four behaviour principles, the work
ladder, exact build and test commands, and ROM script traps. Added three project skills and
this knowledge layer. Removed the duplicate rule copies.
Files: `AGENTS.md`, `.agents/skills/{plan-change,debug-rom,verify-rom}/SKILL.md`,
`docs/knowledge/{INDEX,PITFALLS,LOG}.md`, `TODO.md`, `docs/MGBA_TEST_CHECKLIST.md`.
Deleted: `.clinerules`, `docs/AGENTS.md`.
Check: file read-back and character count only. No code changed, so no build or test was run.

## [2026-12-11] docs | First `/verify-rom` run: assisted battle

Ran the verification workflow on the assisted-battle change. Full `make -j8` exit 0
(`pokeemerald.gba`, 33,554,432 B); `make check TESTS="Story systems"` 23/23 pass.
Reviewed the diff on both axes: no blocking defect. Two debug-only gaps found and left
unfixed (the debug assisted-loss branch does not heal, and the debug assisted win does not
set the grunt's trainer flag). The story path does both.
Check: build and focused test only. The battle is still not viewed in mGBA.

## [2026-12-11] feature | Bad-friendship capture branch

Added the missing rival branch for a loss with the band below Friendly. A new special
`StorySys_EnableLossScene` arms the no-whiteout flag for both bands, and the Petalburg
Woods loss script branches on the friendship band. The unfriendly branch plays a capture
scene, completes the encounter with `EVIL_OUTCOME_CAPTURE` (Renown floored at 0), keeps the
Devon scene and warps to Petalburg City Pokemon Center. No cell map and no new sprite.
Added a debug reset for the Petalburg Woods scene (encounter, trainer flag, trigger var and
object hide flags) so a used save can replay either rival branch.
Files: `src/story_systems.c`, `include/story_systems.h`, `data/specials.inc`,
`data/maps/PetalburgWoods/scripts.inc`, `data/scripts/debug.inc`, `src/debug.c`, `TODO.md`.
Check: `make -j8`; `make check TESTS="Story systems"` 23/23 pass. Not viewed in mGBA.


## [2026-12-11] fix | Rival scene presentation and cell map

Both Petalburg Woods routes now reset the grunt and the DEVON researcher to their ground
tiles before the scene, so a retry no longer replays movements from stale tiles. Added a
real rival object that walks in and faces the player, and the friendly loss now starts the
2-vs-1 battle in the same scene. The bad branch warps the player into a new fenced holding
pen (`MAP_PETALBURG_WOODS_CELL`, 9x8, secret-base fence metatiles) where the guard taunts,
the rival beats the guard and mocks the player, hands over the Great Ball and the Rustboro
lead, heals and warps to the Pokemon Center.
Files: `data/maps/PetalburgWoods/{map.json,scripts.inc}`, `data/maps/PetalburgWoods_Cell/*`,
`data/layouts/PetalburgWoods_Cell/*`, `data/layouts/layouts.json`,
`data/maps/map_groups.json`, `data/event_scripts.s`, `include/constants/flags.h`.
Check: `make -j8` exit 0 (RWX LOAD warning only). Not viewed in mGBA.

## [2026-12-13] feature | Reusable overworld cinematic framework + Littleroot prototype

Added a script-only cinematic layer: `asm/macros/cinematics.inc` (begin/end, hardware
fades, white flash, camera shake, actor spawn/despawn, movement, sparkle, camera pan) and
shared subroutines in `data/scripts/cinematics.inc`. Prototype scene in Littleroot Town
spawns an Infernape from a hide flag, moves it, plays cry + sparkle + flash/shake, then
despawns and gates on `FLAG_CINEMATIC_PROTOTYPE_DONE`. Message-free reset label shared by
the debug menu and tests. No C, no save-block change, no new tasks.
Files: `asm/macros/cinematics.inc`, `data/scripts/cinematics.inc`,
`data/maps/LittlerootTown/{map.json,scripts.inc}`, `data/scripts/debug.inc`,
`include/constants/flags.h`, `src/debug.c`, `data/event_scripts.s`, `test/cinematics.c`,
`docs/tutorials/cinematics.md`, `TODO.md`, `docs/knowledge/{INDEX,PITFALLS,LOG}.md`.
Check: `make -j8` exit 0 (ROM 80.77%, EWRAM 86.59%, IWRAM 85.51%);
`make check TESTS="Cinematics"` 3/3 pass. Not viewed in mGBA.
## [2026-12-13] feature | 24-bit Renown storage (approved Option 2)

Renown moved from a u16 to one unsigned 24-bit value: low 16 bits stay in
`StorySystemsSave.renown`, the high 8 bits use `DnaSamplesSave.reserved[0]` (0x64). Both
save blocks keep their size and every offset; a new `STATIC_ASSERT` pins the reserved byte
offset. `Renown_Get/Set/Add/AddOnce` are the only accessors and the only place that clamps
(0..`STORY_RENOWN_MAX` = 16,777,215). The high byte is only touched after
`DnaSamples_EnsureInit()`, which wipes the DNA block only when its magic is missing, so old
saves get a zero high byte with the low 16 bits kept, valid saves keep their collection,
and repeated initialization is harmless. Scripts read the value in two u16 parts
(`StorySys_GetRenown` low, new `StorySys_GetRenownHigh` high); `gSpecialVar_Result` is not
wide enough for one call. Debug story-state text now prints 8 digits. New tests cover the
65,535/65,536 boundary, 83,500, 99,500, the maximum, overflow, underflow and all three
initialization paths.
Files: `include/config/story_systems.h`, `include/story_systems.h`, `src/story_systems.c`,
`include/dna_samples.h`, `src/dna_samples.c`, `src/debug.c`, `data/specials.inc`,
`test/story_systems.c`, `TODO.md`.
Check: `make check TESTS="Story systems"`; `make -j8`. Not viewed in mGBA.
## [2026-12-13] feature | Legendary discovery registration and one-time Renown

A species is now discovered when a scripted wild battle against it starts. The roster
table gained a renownClass column (54 Common / 21 Rare / 29 Extremely Rare / Arceus), so
there is still one classification table. DnaSamples_RegisterDiscovery() marks the saved
bit first and pays Renown_Add() only when that bit was newly set, so repeated encounters,
a second path and alternate forms cannot pay twice. The six scripted-wild start functions
in src/battle_setup.c call a new helper; ordinary wild and trainer battles never do.
Files: src/data/dna_sample_species.h, include/constants/dna_samples.h,
include/config/story_systems.h, include/dna_samples.h, src/dna_samples.c,
src/battle_setup.c, include/battle_setup.h, src/story_systems.c,
include/story_systems.h, data/specials.inc, src/debug.c, test/story_systems.c, TODO.md.
Check: make -j8 exit 0; make check TESTS="Story systems" clean. Not played in mGBA.
