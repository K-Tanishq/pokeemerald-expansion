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
## [2026-12-13] feature | special encounters: 10% spawns, level 100, no capture

Wild encounters now start with one roll out of 10,000 in
`SpecialEncounters_TrySpawnWildMon()`: 500 Common, 300 Rare, 199 Extremely Rare, 1 Arceus,
and 9,000 normal. The categories are exclusive and the species is a uniform pick inside
its category, so Arceus never gets the Extremely Rare chance. The hook sits in
`TryGenerateWildMon` (land, water, rock smash, Sweet Scent) and `FishingWildEncounter`;
Battle Pike and Battle Pyramid are skipped because they replace the created species, and
`TryDoDoubleWildBattle` refuses a special lead so one attempt cannot create two Pokemon.
Special species are created at level 100, and `DnaSamples_RegisterDiscovery` pays their
Renown once. Scripted encounters get the same level through
`SpecialEncounters_EnforceLevel` in `BattleSetup_RegisterScriptedEncounterDiscovery`.
Capture prevention is a roster check in `Cmd_handleballthrow` before the odds are computed,
so a Master Ball cannot work; `HandleAction_ThrowBall` skips the ball removal and the
victory catch path refuses the same species. Debug helpers live under
Utilities > Story Systems ("Force special encounter...", "Inspect special encounter").
Files: src/special_encounters.c, include/special_encounters.h,
include/config/story_systems.h, include/dna_samples.h, src/dna_samples.c,
src/wild_encounter.c, src/battle_setup.c, src/battle_script_commands.c, src/battle_util.c,
src/story_systems.c, include/story_systems.h, data/specials.inc, src/debug.c,
data/scripts/debug.inc, test/story_systems.c, TODO.md.
Check: `make -j8`; `make check TESTS="Story systems"`. Not played in mGBA.
## [2026-12-13] feature | special encounters: 10% spawns, level 100, no capture

Wild encounters now start with one roll out of 10,000 in
: 500 Common, 300 Rare, 199 Extremely Rare, 1 Arceus,
and 9,000 normal. The categories are exclusive and the species is a uniform pick inside
its category, so Arceus never gets the Extremely Rare chance. The hook sits in
 (land, water, rock smash, Sweet Scent) and ;
Battle Pike and Battle Pyramid are skipped because they replace the created species, and
 refuses a special lead so one attempt cannot create two Pokémon.
Special species are created at level 100, and  pays their
Renown once. Scripted encounters get the same level through
 in .
Capture prevention is a roster check in  before the odds are computed,
so a Master Ball cannot work;  skips the ball removal and the
victory catch path refuses the same species. Debug helpers live under
Utilities > Story Systems ("Force special encounter…", "Inspect special encounter").
Files: src/special_encounters.c, include/special_encounters.h,
include/config/story_systems.h, include/dna_samples.h, src/dna_samples.c,
src/wild_encounter.c, src/battle_setup.c, src/battle_script_commands.c, src/battle_util.c,
src/story_systems.c, include/story_systems.h, data/specials.inc, src/debug.c,
data/scripts/debug.inc, test/story_systems.c, TODO.md.
Check: Memory region         Used Size  Region Size  %age Used
           EWRAM:      227000 B       256 KB     86.59%
           IWRAM:       28020 B        32 KB     85.51%
             ROM:    27104984 B        32 MB     80.78%
cd build/emerald && arm-none-eabi-ld -Map ../../pokeemerald.map --print-memory-usage --gc-sections -T ../../ld_script_modern.ld -o ../../pokeemerald.elf <objs> <libs> | cat
tools/gbafix/gbafix pokeemerald.elf -t"POKEMON EMER" -cBPEE -m01 -r0 --silent
arm-none-eabi-objcopy -O binary pokeemerald.elf pokeemerald.gba
tools/gbafix/gbafix pokeemerald.gba -p --silent; /usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/psyblade.o test/battle/move_effect/psyblade.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/psycho_shift.o test/battle/move_effect/psycho_shift.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/psyshock.o test/battle/move_effect/psyshock.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/psywave.o test/battle/move_effect/psywave.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/purify.o test/battle/move_effect/purify.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/pursuit.o test/battle/move_effect/pursuit.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/quash.o test/battle/move_effect/quash.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/quiver_dance.o test/battle/move_effect/quiver_dance.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/rage.o test/battle/move_effect/rage.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/raging_bull.o test/battle/move_effect/raging_bull.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/rapid_spin.o test/battle/move_effect/rapid_spin.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/recoil_if_miss.o test/battle/move_effect/recoil_if_miss.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/reflect_damage.o test/battle/move_effect/reflect_damage.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/rest.o test/battle/move_effect/rest.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/retaliate.o test/battle/move_effect/retaliate.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/revenge.o test/battle/move_effect/revenge.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/revival_blessing.o test/battle/move_effect/revival_blessing.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/role_play.o test/battle/move_effect/role_play.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/roost.o test/battle/move_effect/roost.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/round.o test/battle/move_effect/round.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/safeguard.o test/battle/move_effect/safeguard.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/sandstorm.o test/battle/move_effect/sandstorm.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effects_combined/barb_barrage.o test/battle/move_effects_combined/barb_barrage.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effects_combined/flinch_status.o test/battle/move_effects_combined/flinch_status.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effects_combined/hyperspace_fury.o test/battle/move_effects_combined/hyperspace_fury.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effects_combined/mind_blown.o test/battle/move_effects_combined/mind_blown.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effects_combined/toxic_thread.o test/battle/move_effects_combined/toxic_thread.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/aromatherapy.o test/battle/move_effect_secondary/aromatherapy.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/bug_bite.o test/battle/move_effect_secondary/bug_bite.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/clear_smog.o test/battle/move_effect_secondary/clear_smog.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/confusion.o test/battle/move_effect_secondary/confusion.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/dire_claw.o test/battle/move_effect_secondary/dire_claw.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/flame_burst.o test/battle/move_effect_secondary/flame_burst.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/freeze.o test/battle/move_effect_secondary/freeze.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/incinerate.o test/battle/move_effect_secondary/incinerate.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/leech_seed.o test/battle/move_effect_secondary/leech_seed.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/order_up.o test/battle/move_effect_secondary/order_up.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/poison.o test/battle/move_effect_secondary/poison.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/recharge.o test/battle/move_effect_secondary/recharge.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/reflect.o test/battle/move_effect_secondary/reflect.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/salt_cure.o test/battle/move_effect_secondary/salt_cure.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/smack_down.o test/battle/move_effect_secondary/smack_down.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/spd_minus_2.o test/battle/move_effect_secondary/spd_minus_2.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/stealth_rock.o test/battle/move_effect_secondary/stealth_rock.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/thrash.o test/battle/move_effect_secondary/thrash.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect_secondary/tri_attack.o test/battle/move_effect_secondary/tri_attack.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/semi_invulnerable.o test/battle/move_effect/semi_invulnerable.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/shell_side_arm.o test/battle/move_effect/shell_side_arm.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/shell_trap.o test/battle/move_effect/shell_trap.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/shore_up.o test/battle/move_effect/shore_up.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/skill_swap.o test/battle/move_effect/skill_swap.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/sky_drop.o test/battle/move_effect/sky_drop.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/sleep_talk.o test/battle/move_effect/sleep_talk.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/snipe_shot.o test/battle/move_effect/snipe_shot.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/snowscape.o test/battle/move_effect/snowscape.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/solar_beam.o test/battle/move_effect/solar_beam.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/special_attack_down.o test/battle/move_effect/special_attack_down.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/special_attack_up_3.o test/battle/move_effect/special_attack_up_3.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/special_attack_up.o test/battle/move_effect/special_attack_up.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/special_defense_down.o test/battle/move_effect/special_defense_down.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/special_defense_up_2.o test/battle/move_effect/special_defense_up_2.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/speed_down_2.o test/battle/move_effect/speed_down_2.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/speed_swap.o test/battle/move_effect/speed_swap.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/spicy_extract.o test/battle/move_effect/spicy_extract.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/spite.o test/battle/move_effect/spite.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/stat_swap.o test/battle/move_effect/stat_swap.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/stealth_rock.o test/battle/move_effect/stealth_rock.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/sticky_web.o test/battle/move_effect/sticky_web.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/stomping_tantrum.o test/battle/move_effect/stomping_tantrum.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/stored_power.o test/battle/move_effect/stored_power.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/struggle.o test/battle/move_effect/struggle.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/substitute.o test/battle/move_effect/substitute.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/sunny_day.o test/battle/move_effect/sunny_day.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/super_effective_on_arg.o test/battle/move_effect/super_effective_on_arg.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/swallow.o test/battle/move_effect/swallow.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/synthesis.o test/battle/move_effect/synthesis.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/take_heart.o test/battle/move_effect/take_heart.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/taunt.o test/battle/move_effect/taunt.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/telekinesis.o test/battle/move_effect/telekinesis.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/tera_blast.o test/battle/move_effect/tera_blast.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/terrain_boost.o test/battle/move_effect/terrain_boost.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/tickle.o test/battle/move_effect/tickle.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/topsy_turvy.o test/battle/move_effect/topsy_turvy.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/torment.o test/battle/move_effect/torment.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/toxic.o test/battle/move_effect/toxic.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/toxic_thread.o test/battle/move_effect/toxic_thread.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/trick.o test/battle/move_effect/trick.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/triple_kick.o test/battle/move_effect/triple_kick.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/trump_card.o test/battle/move_effect/trump_card.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/two_typed_move.o test/battle/move_effect/two_typed_move.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/uproar.o test/battle/move_effect/uproar.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/venom_drench.o test/battle/move_effect/venom_drench.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/water_sport.o test/battle/move_effect/water_sport.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/will_o_wisp.o test/battle/move_effect/will_o_wisp.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_effect/wonder_room.o test/battle/move_effect/wonder_room.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/accuracy_50_in_sun.o test/battle/move_flags/accuracy_50_in_sun.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/always_hits_in_rain.o test/battle/move_flags/always_hits_in_rain.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/critical_hit_stage.o test/battle/move_flags/critical_hit_stage.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/damages_underground.o test/battle/move_flags/damages_underground.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/explosion.o test/battle/move_flags/explosion.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/ignore_type_if_flying_and_ungrounded.o test/battle/move_flags/ignore_type_if_flying_and_ungrounded.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/move_has_no_effect_on_same_type.o test/battle/move_flags/move_has_no_effect_on_same_type.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/move_flags/recoil.o test/battle/move_flags/recoil.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/starting_status/general.o test/battle/starting_status/general.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/starting_status/side_timers.o test/battle/starting_status/side_timers.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/starting_status/weather.o test/battle/starting_status/weather.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/status1/burn.o test/battle/status1/burn.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/status1/frostbite.o test/battle/status1/frostbite.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/status1/poison.o test/battle/status1/poison.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/status1/sleep.o test/battle/status1/sleep.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/weather/hail.o test/battle/weather/hail.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/weather/sandstorm.o test/battle/weather/sandstorm.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/test/battle/weather/sunlight.o test/battle/weather/sunlight.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/src/special_encounters.o src/special_encounters.c
/usr/libexec/gcc/arm-none-eabi/15.2.0/cc1 -quiet <flags> -o build/emerald-test/src/trade.o src/trade.c
cd build/emerald-test && arm-none-eabi-ld -T ld_script_test.ld -o ../../pokeemerald-test.elf <objects> <test-objects> <lib>
tools/gbafix/gbafix pokeemerald-test.elf -t"POKEMON EMER" -cBPEE -m01 -r0 -d0 --silent
tools/patchelf/patchelf pokeemerald-test.elf gTestRunnerArgv "Story systems\0"
tools/patchelf/patchelf pokeemerald-test-headless.elf gTestRunnerHeadless '\x01' gTestRunnerSkipIsFail "\x00"
tools/mgba-rom-test-hydra/mgba-rom-test-hydra tools/mgba/mgba-rom-test arm-none-eabi-objcopy pokeemerald-test-headless.elf
[0] Story systems: scripted special encounter shares level 100 and the one-time reward: [31mFAIL[0m
test/story_systems.c:1258: EXPECT_EQ(40, 100) failed
[0] Story systems: level 100 applies to specials only: [31mFAIL[0m
test/story_systems.c:1236: EXPECT_EQ(50, 100) failed
[0] Story systems: random special encounter is level 100 and pays once: [31mFAIL[0m
test/story_systems.c:1224: EXPECT failed
[0] Story systems: every category picks its own species uniformly: [32mPASS[0m
[0] Story systems: special encounter rates are exact and exclusive: [32mPASS[0m
[0] Story systems: debug reset re-opens a completed encounter: [32mPASS[0m
[0] Story systems: solo loss allows a retry that pays the assisted Renown row: [32mPASS[0m
[0] Story systems: snapshot is not captured for unrelated battles: [32mPASS[0m
[0] Story systems: a second encounter loss keeps the first pending snapshot: [32mPASS[0m
[0] Story systems: enemy snapshot rejects mismatches and writes nothing: [32mPASS[0m
[0] Story systems: enemy snapshot leaves unentered slots untouched: [32mPASS[0m
[0] Story systems: enemy snapshot restores HP and status, fainted stays fainted: [32mPASS[0m
[0] Story systems: enemy snapshot captures entered slots on a loss: [32mPASS[0m
[0] Story systems: discovery and Renown stay in the save blocks: [32mPASS[0m
[0] Story systems: scripted battle start registers discovery, ordinary battles do not: [32mPASS[0m
[0] Story systems: first discovery pays once and forms share the record: [32mPASS[0m
[0] Story systems: every roster entry has one approved class and reward: [32mPASS[0m
[0] Story systems: DNA sample bitsets, counts and event-only flags: [32mPASS[0m
[0] Story systems: DNA samples init, lookup and form mapping: [32mPASS[0m
[0] Story systems: completing an encounter pays once and blocks re-entry: [32mPASS[0m
[0] Story systems: battle loss clears only a matching encounter: [32mPASS[0m
[0] Story systems: begin, rival help, loss, and end encounter: [32mPASS[0m
[0] Story systems: three-bit encounter state round trip and isolation: [32mPASS[0m
[0] Story systems: scaling touches only designated opponents and fills HP: [32mPASS[0m
[0] Story systems: level calculation before and after badge six: [32mPASS[0m
[0] Story systems: encounter table rows: [32mPASS[0m
[0] Story systems: script specials expose renown without truncation: [32mPASS[0m
[0] Story systems: renown migration for new, valid and old saves: [32mPASS[0m
[0] Story systems: renown clamps at 0 and STORY_RENOWN_MAX: [32mPASS[0m
[0] Story systems: renown stores 24 bits across both save blocks: [32mPASS[0m
[0] Story systems: Renown_AwardEncounter pays once and rejects bad input: [32mPASS[0m
[0] Story systems: renown is floored at zero and paid once per flag: [32mPASS[0m
[0] Story systems: friendship one-shot guard and invalid inputs: [32mPASS[0m
[0] Story systems: friendship clamps to 0..100 and bands follow thresholds: [32mPASS[0m
[0] Story systems: friendship defaults and invalid character: [32mPASS[0m
[0] Story systems: save layout sizes and offsets: [32mPASS[0m

  [31mFAILED[0m tests:
  - [31mtest/story_systems.c:1250[0m: Story systems: scripted special encounter shares level 100 and the one-time reward: 1258: EXPECT_EQ(40, 100) failed
  - [31mtest/story_systems.c:1230[0m: Story systems: level 100 applies to specials only: 1236: EXPECT_EQ(50, 100) failed
  - [31mtest/story_systems.c:1186[0m: Story systems: random special encounter is level 100 and pays once: 1224: EXPECT failed

- Tests [31mFAILED[0m:          3    Add TESTS='X' to run tests with the defined prefix.
- Tests [32mPASSED[0m:          33
- Tests [34mTOTAL[0m:           36. Not played in mGBA.

- 2026-12-13: Added session flag SpecialEncounters_IsCurrentBattleSpecial; set in PrepareEncounterPokemon/TrySpawnWildMon, cleared in trainer battles. Used in ball consumption, capture refusal and run-away trapping checks. Rebuilt, tests 36/36.
- 2026-12-15: DNA Samples UI Phase A: added read-only Renown-class helpers DnaSamples_GetClassCount, DnaSamples_GetClassMember and DnaSamples_GetClassDiscoveredCount in src/dna_samples.c, with 3 tests in test/story_systems.c. 39/39 tests pass. No save change.
- 2026-12-15: DNA Samples UI Phase B: new src/dna_samples_menu.c and include/dna_samples_menu.h with CB2_DnaSamplesMenu. Header, four-class ListMenu and footer on BG0; reads only existing APIs. Not in the Start Menu yet and not viewed in mGBA. Build passes.
- 2026-12-15: DNA Samples UI Phase C: added DNA SAMPLES to BuildNormalStartMenu when DnaSamples_GetDiscoveredCount() > 0, with StartMenuDnaSamplesCallback using the Pokedex transition order. Enlarged sCurrentStartMenuActions to 10 and use 15-pixel rows when a menu has 10 entries. CB2_DnaSamplesMenu is linked. Tests pass, build passes.
- 2026-12-15: DNA Samples UI Phase D: widened the Start Menu window to 10 tiles only when DNA SAMPLES is present, fixing the clipped label. Added the four Renown-class species lists inside dna_samples_menu.c with hidden names/dex numbers, four-row ListMenu scrolling, footer placeholder messages and B-to-class-list return. No save changes; 840 bytes new static EWRAM. Build passes, Story systems 39/39 pass.
- 2026-12-15: DNA Samples UI Phase E: added the discovered-species details view inside dna_samples_menu.c with one existing monster icon, class, first-discovery reward and DISCOVERED/DEFEATED status. B returns to the same species list row. Icon sprite and palette tags are freed on every exit. No save or data changes. Build passes, Story systems 39/39 pass.
- 2026-12-15: DNA Samples UI Phase F: audited the full data, menu, Start Menu, icon and save paths. No defect found; no code change. Build passes, Story systems 39/39 pass. Reported that MarkDefeated has no gameplay caller outside tests (out of scope).
- 2026-12-16: Fixed Mega Stone discovery loop. Clearing the finished player step state on interaction finish/unlock stops the stale tookStep from re-triggering the discovered stone; added active-interaction re-entry guards and a finish/unlock regression test. Build passes; Mega stones 5/5, SaveBlock 3/3, Story systems 39/39 pass. Not played in mGBA.
- 2026-12-16: Removed Mega Stone reverse walk. The temporary mon now stops at the stone or before the blocker and waits; controls unlock until the player catches up, then reaction/prompt runs and the mon is removed in place. Added state-machine regression seams and tests. Build and tests recorded in final report. Not played in mGBA.
- 2026-12-16: Finalized Mega Stone interaction flow. Added the sense message before spawn/movement, the discovery message on catch-up, a one-time catch-up check against the stored destination, return-to-ball at the current tile, and cleanup on connection transitions (`LoadMapFromCameraTransition`). Mega stones 14/14, SaveBlock 3/3, Story systems 39/39 pass; main build passes. Not played in mGBA.
- 2026-12-16: Fixed Mega Stone popup, retrigger, map-exit cleanup and crash. Added `closemessage` to the sense/discovery scripts, skipped already discovered stones in `OnPlayerStep`, moved visible-stone spawning after object-event initialization, and made cleanup idempotent and script-safe. Mega stones 17/17, SaveBlock 3/3, Story systems 39/39 pass; main build passes. Not played in mGBA.
- 2026-12-17: Added a controlled Mega Stone blocker test scenario. Aggron/Aggronite (different from the Sceptile/Sceptilite normal-flow test) is placed behind the Cut tree at Route 116 (25,5) only through the debug menu, without changing production placement data or save layout. Added capable and no-Cut debug setup scripts. Main build passes; Mega stones 17/17, SaveBlock 3/3, Story systems 39/39 pass. Not played in mGBA.
- 2026-12-17: Replaced Chansey/Chanseyite with Pidgeot/Pidgeotite in the Petalburg Woods blocker test. Both debug blocker scripts now also give a Pidgeot, and the debug menu entries are in src/debug.c. Not played in mGBA.
- 2026-12-17: Moved the Petalburg Woods Pidgeotite test stone from (34,23) to (20,10), directly on the east/alcove side of Cut tree #1 at (19,10), elevation 3. Detection origin is the player's current tile in MegaStone_OnPlayerStep; detection allows dx^2 + dy^2 <= 100. At the natural approach tile (18,10), dx = -2, dy = 0, distance^2 = 4 (2 tiles), within the 10-tile radius. Map BFS confirms the east side is unreachable with the cut trees present and reachable after cutting (19,10). Debug warp unchanged at Route 116 (20,6) so the Aggronite scenario is untouched. Not played in mGBA.
- 2026-12-17: Added self-contained Petalburg Woods debug entries "Mega Stone Test: Petalburg Woods (Pidgeotite)" and "Mega Stone Test: Petalburg Woods (No Cut)". Each gives an eligible Pidgeot if needed (with Cut for the capable entry), places Pidgeotite at (20,10), clears its discovered/collected bits, warps directly to (18,10), and faces the player east toward the Cut tree at (19,10) through a map-load field callback. Existing Route 116 blocker entries are unchanged. Main build and focused tests pass; not played in mGBA.
- 2026-12-18: Fixed the shared Mega Stone cancellation loop. `FinishInteractionAndUnlock` now suppresses an unresolved stone until the player leaves its 10-tile detection radius or changes map; suppression is cleared on map transition/load and never marks the stone discovered or collected. Added tests for blocker-cancel + step + radius retry, insufficient field-move cancel, and successful Cut discovery. Mega stones 20/20, SaveBlock 3/3, Story systems 39/39, main build pass. Not played in mGBA.
- 2026-12-18: Implemented Three-Trainer Starter System Phase B. Emerald starters are now Turtwig/Chimchar/Piplup (slots 0/1/2, level 5); added StarterOwnership API with NEW_SINNOH/LEGACY_HOENN/UNKNOWN classification using FLAG_SYSTEM_NEW_SINNOH (0x21) set after selection and shared new-game/quickstart clearing. Added full stage plus Ancestral form ownership, updated IsStarterInParty, credits starter lookup and Petalburg PC starter dialogue while preserving legacy Hoenn behavior. Starter ownership 15/15, Story systems 39/39, SaveBlock 3/3, Emerald build pass (ROM 80.83%). FireRed Phase B objects and event_scripts compile; full FireRed build still stops on unchanged dna_samples SaveBlock1 size assertion. Not played in mGBA.
- 2026-12-20: Implemented Three-Trainer Starter System Phase C. Male player uses Red, female player uses Leaf, rival is always Blue (no gender branch, Brendan special-movement fallbacks), and new CharacterIdentity API maps the third trainer (male player → Leaf, female player → Red). Red/Green/Blue assets and palettes are available in Emerald with an isolated Red/Leaf animation table using FRLG run animations; FRLG guards keep the remaining assets unchanged. PARTNER_RIVAL uses isolated helper with temporary TRAINER_PIC_BRENDAN back portrait. Tests: Character identity 6/6, Starter ownership 15/15, SaveBlock 3/3 pass; 15 changed FireRed objects compile; Emerald build passes. Full FireRed build still blocked by pre-existing dna_samples SaveBlock1 size assertion. Not played in mGBA.
- 2026-12-21: Implemented Three-Trainer Starter System Phase E. Added third trainer Red/Leaf with six trainer IDs 855–860, five new-system cameo objects, optional Lilycove battle, mother-dialogue correction, and FireRed/LeafGreen compatibility fixes (FRLG SaveBlock1 size assertion 0x3D8C vs 0x3CD0, FRLG guards for Emerald-only story vars, zero-mapped Emerald flags in flags_frlg.h). Full Emerald, FireRed, and LeafGreen builds pass. Third trainer 5/5, Rival trainer 8/8, Starter ownership 15/15, Character identity 6/6, Story systems 39/39, SaveBlock 3/3 pass. Not played in mGBA.
- 2026-12-21: Implemented Three-Trainer Starter System Phase F. Integrated Ancestral Relics into StarterOwnership with a shared relic-to-line table and `StarterOwnership_GetLineForRelic`/`StarterOwnership_OwnsLine`; `StarterOwnership_IsOwnedSpecies` and `IsStarterInParty` recognize relic-owned lines while selected-starter/rival/third-trainer behavior stays unchanged. No save, item, battle, map or trainer changes. Starter ownership 23/23, Rival trainer 8/8, Character identity 6/6, Third trainer 5/5, Story systems 39/39, SaveBlock 3/3, Ancestral Resonance 13/13 pass; full Emerald, FireRed and LeafGreen builds pass. Not played in mGBA.
- 2026-12-22: Implemented the Three-Trainer Starter System Phase E GBA test suite. Added the Emerald-only debug menu category "Phase E Tests…" with 28 A–F entries and an isolated helper module (src/phase_e_test_suite.c, include/phase_e_test_suite.h, include/constants/phase_e_test_suite.h) plus debug scripts in data/scripts/debug.inc. Tests configure and validate new-system/legacy identity, starter, cameo visibility, Lilycove third-trainer battle, five Blue rival encounters, Blue's mother scene, and legacy Hoenn state, then warp with facing applied by a field callback. Added 10 unit tests in test/phase_e_test_suite.c. Phase E 10/10 pass; full Emerald, FireRed, and LeafGreen builds pass. Not played in mGBA.
- 2026-12-23: Implemented the Three-Trainer Starter System Phase G GBA test suite. Added the Emerald-only debug menu category "Phase G Tests…" with 19 A–H entries and an isolated helper module (`src/phase_g_test_suite.c`, `include/phase_g_test_suite.h`, `include/constants/phase_g_test_suite.h`) plus debug scripts in `data/scripts/debug.inc`. Entries set system, party, and Bag state, query production StarterOwnership and `IsStarterInParty` APIs, validate setup, show actual API results, and snapshot/restore Bag, party, and PC state. Added 8 tests in `test/phase_g_test_suite.c`. Phase G 8/8, Starter ownership 23/23, Ancestral Resonance 5/5, Phase E 10/10, Rival trainer 8/8, Character identity 6/6, Third trainer 5/5, Story systems 39/39, SaveBlock 3/3 pass; full Emerald, FireRed, and LeafGreen builds pass. Not played in mGBA.
- 2026-12-23: Made the build workflow Emerald-only. Removed the FireRed/LeafGreen version branches and `firered`/`leafgreen` targets from `Makefile`, removed the FRLG CI jobs from `.github/workflows/build.yml`, removed `docs/tutorials/how_to_frlg.md` and its images, updated `AGENTS.md`, `INSTALL.md`, `docs/SUMMARY.md` and `docs/knowledge/PITFALLS.md`, and deleted generated FRLG ROMs, ELF/map files, `build/firered` and `build/leafgreen`. Shared FRLG source compatibility guards were unchanged. `make clean` and a clean `make -j8` pass; only `pokeemerald.gba` is produced. Not viewed in mGBA.

## [2026-12-23] fix | Phase E corrections: Lilycove, Blue/Leaf/Red identity, mother house, Oldale intro

Moved the Lilycove third trainer to land (17,34) elevation 3 and the debug warp to (17,35) facing north. Aligned new-system naming, dialogue and graphics with Blue as the rival and Leaf (male player) or Red (female player) as the third trainer; added the exact new-system mother line and pre-starter house-scene gating while keeping legacy Hoenn May/Brendan paths. Fixed the Birch-to-Oldale Blue introduction and Route 103 duplicate suppression.
Files: `data/maps/LilycoveCity/{map.json,events.inc}`, `data/maps/LittlerootTown_*House_*/scripts.inc`, `data/maps/OldaleTown/scripts.inc`, `data/maps/Route103/scripts.inc`, `data/maps/LittlerootTown_ProfessorBirchsLab/scripts.inc`, `src/third_trainer.c`, `src/string_util.c`, `src/rival_trainer.c`, `src/trainer_fan_club.c`, `src/pokenav_match_call_data.c`, `data/specials.inc`, `charmap.txt`, focused tests.
Check: `make -j8` exit 0 (ROM 27,198,312 B 81.06%); Phase E 10/10, Rival trainer 8/8, Character identity 6/6, Third trainer 10/10, Starter ownership 23/23, Story systems 39/39, SaveBlock 4/4 pass. Not viewed in mGBA.

## [2026-12-24] fix | Oldale cameo removal, Lilycove warp fix, readable Phase G reports

Removed the Leaf/Red third-trainer cameo from Oldale Town, its object event, visibility handling and unused cameo scripts, and reduced the Phase E suite to 26 entries while keeping Blue's Oldale introduction and Route 103 battle intact. Fixed the stale Phase E Lilycove debug warp from water `(22,37)` to land `(17,35)` (NPC at `(17,34)`); the surfing stop and shallow-water dismount on vanilla Lilycove's east edge are map behaviour, not a regression. Expanded Phase G labels, purposes, and reports with plain-language PASS/FAIL, setup/expected/actual details, mismatch explanations, and Bag-only relic rules while preserving all 19 scenarios.
Files: `data/maps/OldaleTown/{map.json,scripts.inc}`, `data/scripts/debug.inc`, `src/debug.c`, `include/constants/phase_e_test_suite.h`, `include/phase_e_test_suite.h`, `src/phase_e_test_suite.c`, `test/phase_e_test_suite.c`, `test/third_trainer.c`, `include/phase_g_test_suite.h`, `src/phase_g_test_suite.c`, `test/phase_g_test_suite.c`, `TODO.md`.
Check: `make -j8` exit 0 (ROM 27,203,824 B 81.07%); Phase E 10/10, Phase G 8/8, Third trainer 10/10, Character identity 6/6, Rival trainer 8/8, Starter ownership 23/23, SaveBlock 3/3, Story systems 39/39 pass. Not viewed in mGBA.

## [2026-12-24] feature | DNA Samples defeat registration on battle victory

Connected `DnaSamples_MarkDefeated()` to normal battle completion. `SpecialEncounters_TrySpawnWildMon()` records the current DNA-generated encounter species in a session-only marker, and `SpecialEncounters_RegisterDefeatAfterBattle()` is called from `FreeResetData_ReturnToOvOrDoEvolutions()` with the final `gBattleOutcome` before enemy parties are cleared. Only a DNA-generated battle won by the player (`B_OUTCOME_WON`, non-trainer, actual opponent species matching the created encounter) marks the species defeated; running away, losing, ordinary wild battles, trainer battles and static Legendary scripted encounters leave it unmarked. Added 10 focused tests and expanded the Debug > Story Systems state and special encounter inspect screens with defeated count/status.
Files: `include/special_encounters.h`, `src/special_encounters.c`, `src/battle_main.c`, `src/debug.c`, `data/scripts/debug.inc`, `test/story_systems.c`, `TODO.md`.
Check: `make -j8` exit 0 (ROM 27,204,048 B 81.07%); `make check TESTS="Story systems"` 49/49 pass. Not viewed in mGBA.

## [2026-12-24] feature | Infernape Story 1 — Ancestral Rivalry (Phases A–H)

Corrected the earlier planning report to the canonical story and implemented the full storyline. Added `data/maps/AncientForest` (24x20, Petalburg Woods tilesets, two territories plus Rillaboom arena) reached from a Route 121 coord trigger at (20,6); gate checks `FLAG_SYSTEM_NEW_SINNOH` and `FLAG_BADGE06_GET`. Added opening/task/territory dialogue, owner Infernape burst-out cinematic, arena trigger, real battle against `TRAINER_RILLABOOM` (Lv. 48, single Rillaboom), relic discovery before reconciliation, reigning Infernape lift and handshake, and persistent completion. Owner mapping uses Starter Ownership: Turtwig -> Blue, Chimchar -> Green, Piplup -> Leaf/Red. NPC owners keep the relic via `FLAG_INFERNAPE_RELIC_KEPT_BY_NPC` and join the battle as AI partners (`PARTNER_BLUE_STORY`, `PARTNER_LEAF_STORY`, `PARTNER_RED_STORY`) because the engine cannot give an NPC control of the player's side. Used unused flags `0x24`-`0x2A` and var `0x404E`; no SaveBlock changes. Added `src/infernape_story.c`, specials, focused tests and Debug -> Story Systems setups.
Files: `data/maps/AncientForest/{map.json,scripts.inc}`, `data/layouts/AncientForest/*`, `data/layouts/layouts.json`, `data/maps/map_groups.json`, `data/maps/Route121/{map.json,scripts.inc}`, `data/event_scripts.s`, `data/specials.inc`, `data/scripts/debug.inc`, `include/constants/{flags.h,vars.h,opponents.h,battle_partner.h,infernape_story.h}`, `include/infernape_story.h`, `src/infernape_story.c`, `src/battle_partner.c`, `src/debug.c`, `src/data/{trainers.party,battle_partners.party}`, `test/infernape_story.c`, `test/battle/{trainer_control.party,partner_control.party}`, `docs/MGBA_TEST_CHECKLIST.md`, `TODO.md`.
Check: `make -j8` exit 0 (ROM 27,213,568 B 81.10%); `make check TESTS="Infernape story"` 8/8 pass; `git diff --check` clean. Not viewed or hand-played in mGBA.

## [2026-12-25] fix | Infernape Story 1 correction, entrance redesign and stabilization

Reworked the existing Infernape Story 1 instead of rebuilding it. Route 121 now has a designed tree-flanked gateway with an approach path, `ANCIENT FOREST` signpost and a warden NPC that controls entry; the old (20,6) automatic trigger is gone. The warden refuses before the 6th Badge and on legacy saves, explains the two territories, inherited champions, trespass and danger on first talk, then offers YES/NO entry and gives a short reminder or post-completion acknowledgement. Ancient Forest `map.bin`/`border.bin` were regenerated with correct 2x2 Petalburg tree blocks and raw border IDs, with clean west/east territories, arrival path, arena and clearing. Opening dialogue no longer recites lore; the warden is the source. Two independent Infernape object events coexist during reconciliation: the trainer-owned Infernape at (17,9) and the reigning champion at (17,8). Removed Green wording and all three story partner IDs/parties/pics/2-vs-1 paths. Fixed the battle crash cause: the owner was cached in `VAR_0x8004`, which `cinematic_shake` overwrote with 2, sending every owner into the Blue multi-partner branch; the owner now lives in `VAR_TEMP_2`. Added `BATTLE_TYPE_INFERNAPE_DUEL` (bit 14) with `InfernapeStory_GetPlayerInfernapeSlot`, arming/consumption helpers, and battle setup/controller/switch/party-screen restrictions so the Chimchar/player path is a real one-on-one Infernape-versus-Rillaboom battle with no switching or replacement. Blue and third-trainer owners use a short overworld victory cinematic with the trainer-owned Infernape, not the reigning champion. Relic discovery still precedes the lift/handshake; ownership and persistence flags are unchanged except unused flag `0x2B` for the warden warning. Debug setups prepare valid parties and include a Legacy Hoenn entry. No SaveBlock changes.
Files: `data/maps/AncientForest/{map.json,scripts.inc}`, `data/layouts/AncientForest/{map.bin,border.bin}`, `data/layouts/Route121/map.bin`, `data/maps/Route121/{map.json,scripts.inc}`, `data/scripts/debug.inc`, `data/specials.inc`, `include/constants/{battle.h,battle_partner.h,flags.h}`, `include/infernape_story.h`, `src/infernape_story.c`, `src/battle_setup.c`, `src/battle_controllers.c`, `src/battle_script_commands.c`, `src/battle_main.c`, `src/battle_partner.c`, `src/data/{trainers.party,battle_partners.party}`, `src/debug.c`, `test/infernape_story.c`, `test/battle/partner_control.party`, `docs/MGBA_TEST_CHECKLIST.md`, `TODO.md`.
Check: `make -j8` exit 0 (ROM 27,213,288 B 81.10%; EWRAM 239,896 B 91.51%; IWRAM 28,028 B 85.53%; only existing RWX warning); `make check TESTS="Infernape story"` 11/11 pass; Rival trainer 8/8, Difficulty 8/8, Character identity 6/6, Starter ownership 23/23, Ancestral Resonance 5/5, SaveBlock 3/3, Story systems 49/49 pass; `git diff --check` clean. Not viewed or hand-played in mGBA; no mGBA screenshots.

## [2026-12-26] fix | Infernape Story 1 correction pass: Route 121 entrance, camera framing, Chimchar debug setup, legacy removal

Restored the corrupted Route 121 fence row from vanilla and rebuilt a clean gateway at y=4 (right cap at 19,4; warden on open ground at 20,4; signpost at 21,4; left cap at 22,4; tree band y=0..3 intact). Ancient Forest cinematics now pan the camera up two tiles before the burst and confrontation, reposition Blue/third/owner Infernape/Rillaboom within the safe frame, remove the camera before the solo duel and relic reveal, and stage the relic sparkle at (16,11) and reigning Infernape at (15,10)->(17,10) while the trainer-owned Infernape stays at (17,11); Rillaboom moved to (18,10). Debug menu now shows the exact `Infernape Story: Chimchar (Player owns)` label and keeps the other story options; the Infernape legacy Hoenn option/scripts/text were removed. Removed starter-system legacy Hoenn enum/functions/branches, legacy gate branches, and Phase E/G legacy entries/menus/tests/fields (Phase E 26->24, Phase G 19->16); added an unmarked-save-never-legacy test and a Chimchar debug setup test for Red/Leaf.
Files: `data/layouts/Route121/map.bin`, `data/maps/Route121/{map.json,scripts.inc}`, `data/maps/AncientForest/{map.json,scripts.inc,events.inc}`, `data/scripts/debug.inc`, `src/debug.c`, `include/starter_ownership.h`, `src/starter_ownership.c`, `include/constants/phase_e_test_suite.h`, `include/phase_e_test_suite.h`, `src/phase_e_test_suite.c`, `include/constants/phase_g_test_suite.h`, `include/phase_g_test_suite.h`, `src/phase_g_test_suite.c`, `include/constants/flags.h`, `test/{infernape_story,starter_ownership,phase_e_test_suite,phase_g_test_suite}.c`, `docs/MGBA_TEST_CHECKLIST.md`, `TODO.md`.
Check: `make -j8` exit 0 (ROM 27,210,504 B 81.09%, EWRAM 239,896 B 91.51%, IWRAM 28,028 B 85.53%); `make check TESTS="Infernape story"` 12/12, Character identity 6/6, Starter ownership 20/20, Ancestral Resonance 5/5, Story systems 49/49, Phase G 7/7, Phase E 9/9 pass; `git diff --check` exit 0. Not viewed or hand-played in mGBA; no mGBA screenshots.

## [2026-12-26] fix | Infernape Story 1 confrontation trigger moved to approach tile

The Ancient Forest confrontation coord trigger covered the old y=13 row from x=12..21, so the cinematic started too early on approach. Rillaboom is at (18,10) facing down; replaced the ten triggers with one trigger at (18,11), the tile directly in front of Rillaboom. The confrontation script now checks `FLAG_INFERNAPE_STORY_DONE` and turns the player to face up before the cinematic, and the existing `VAR_INFERNAPE_STORY_STATE` 1 -> 2 and completion flag stop repeats. Staging, dialogue, battle handling and progression are unchanged. Updated the mGBA checklist step C.1.
Files: `data/maps/AncientForest/map.json`, `data/maps/AncientForest/events.inc` (regenerated), `data/maps/AncientForest/scripts.inc`, `docs/MGBA_TEST_CHECKLIST.md`, `TODO.md`.
Check: `make -j8` exit 0; `make check TESTS="Infernape story"` pass; `git diff --check` clean. Not viewed or hand-played in mGBA.
