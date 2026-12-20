# TODO — open items for the story systems

Tracks every gap, pending decision and known caveat from the audit and from Phases 1–4.
The full design rationale lives in the blueprint document
*ROM Hack Systems Blueprint — Friendship, Renown, Evil-Org Encounters, Legendaries*
(artifact `01a251b2-080e-72fe-817e-fc1e354ace94`).

This file is the only home for current state. History is in `docs/knowledge/LOG.md`,
reusable traps in `docs/knowledge/PITFALLS.md`, and the reading order in
`docs/knowledge/INDEX.md`.

Status legend: **[decide]** needs a design decision, **[build]** needs code/content,
**[verify]** implemented but not proven on hardware/emulator, **[done]** shipped.

---

## 0. Done so far

**[done] Phase 1 — save foundation.**
`struct StorySystemsSave` (52 B, exactly fills the old `SaveBlock1` filler) with
`STATIC_ASSERT`. `StorySystems_Init()` in `NewGameInitData`, lazy default migration for
pre-system saves. `gSaveblock1`/`gSaveblock2` addresses unchanged (`0x0200fec4` /
`0x02013c14`).

**[done] Phase 2 — friendship + renown.**
16 characters (`constants/story_characters.h`, script-visible `#define`s), bands derived
from config, clamped adders, flag-guarded one-shot adders, 6 script specials.

**[done] Phase 3 — encounter table + level scaling.**
`EvilEncounter_ScaleOpponentParties` scales *both* opponent slots after party creation in
`DoTrainerBattle`; table has two rows:
- `TRAINER_GRUNT_PETALBURG_WOODS` → encounter 1 (solo story fight, wired in Petalburg Woods)
- `TRAINER_GRUNT_RUSTURF_TUNNEL` → encounter 2 (second opponent in the debug double battle)
Debug double battle: Debug menu → Utilities → "Story Double Encounter"
(`Debug_EventScript_StoryDoubleEncounter`).

**[done] Phase 4 (C layer) — encounter state machine + good-branch flag plumbing.**
- Per-encounter 3-bit state machine: `EVIL_ENC_NOT_STARTED` … `EVIL_ENC_FAILED_LOCKED`
  (`constants/story_systems.h`), accessors `EvilEncounter_GetState/SetState`.
- Renown reward table by rank × outcome (`STORY_RENOWN_*` in config) with a per-encounter
  `rewardPaid` bit; `Renown_AwardEncounter()` can never pay twice.
- Specials: `StorySys_EnableRivalHelp` (arms `B_FLAG_NO_WHITEOUT`),
  `StorySys_EncounterLost` (state → `EVIL_ENC_SOLO_LOST`, disarms the flag),
  `StorySys_CompleteEncounter` (awards Renown once, state → `EVIL_ENC_COMPLETED`),
  `StorySys_GetEncounterState`.
- `B_FLAG_NO_WHITEOUT` / `WE_FLAG_NO_CATCHING` no longer share flag `0`:
  `FLAG_TEMP_NO_WHITEOUT` (7) and `FLAG_TEMP_NO_CATCHING` (8). (`FLAG_TEMP_5/6` turned
  out to be used by FR/LG content, so 7/8 were chosen instead.)
- Petalburg Woods scene: if the rival's band is Friendly or better, the no-whiteout flag
  is armed before the grunt battle; a loss runs `PetalburgWoods_EventScript_StoryLost`
  (state recorded, party healed, rival rescue message); a win calls
  `StorySys_CompleteEncounter` with `EVIL_OUTCOME_SOLO`.

**[done] Phase 4.5 — legendary / DNA-sample save foundation.**
- `struct DnaSamplesSave` (0x68 B) replaces the old `Pokedex.filler[0x68]`; `struct Pokedex`
  stays 0x78 B and `SaveBlock2` 0xF2C B. Magic `0x31414E44` ("DNA1") + version 1 identify
  initialised data, re-checked lazily on access so an old save loaded after a new one still
  migrates. No all-zero sentinel anymore.
- `struct StorySystemsSave` unchanged at 52 B: `activeEncounterTrainerId` (u16) became
  `activeEncounterId` (u8) + `reserved0` (u8). Both fillers are permanently consumed;
  `STATIC_ASSERT(FREE_EXTRA_SEEN_FLAGS_SAVEBLOCK1 == FALSE)` and the SaveBlock2 equivalent
  now fail the build if either is flipped.
- 105-species classification table (`src/data/dna_sample_species.h`): 94 core + 11 Ultra
  Beasts, Paradox excluded, alternate forms map to one entry, Groudon/Kyogre/Rayquaza
  flagged `DNA_SAMPLE_FLAG_EVENT_ONLY`.
- One battle = one encounter: table rows share an `encounterId`; `StorySys_BeginEncounterForDouble`
  reads `VAR_0x8004`/`VAR_0x8005`, both opponents resolve to the same id, and the active id is
  cleared on loss/lock so stale ids cannot leak into the next encounter.
- `StorySys_EnableRivalHelp` validates encounter + friendship internally;
  `StorySys_CompleteEncounter` refuses `FAILED_LOCKED` and already-resolved encounters; the
  reward bit alone is no longer sufficient.
- Scaling uses the highest party level from `gParties[B_TRAINER_PLAYER]` (not the save-time copy),
  scales each opponent slot independently, +2 pre-badge-6, −5 grunts / −1 others post-badge-6,
  clamped 1..100.
- Boss Renown fixed at 100 solo / 80 assisted / 50 capture.
- `ITEM_DNA_SAMPLES` (877) added as a single Key Item (placeholder icon, not obtainable yet);
  per-species records live in `DnaSamplesSave`, not the bag.

**[done] Phase 5 — persistent enemy battle-state snapshot.**
- `struct EnemyBattleSnapshotSave` (64 B) lives at `DnaSamplesSave + 0x24`, inside the
  former reserved area; `DnaSamplesSave` stays exactly 0x68 B (4 reserved bytes left) and
  `discovered` (0x05) / `defeated` (0x13) do not move.
- Two opponent slots × 6 party slots: absolute `hp[6]` + `status[6]` (persistent STATUS1
  bits only), `enteredMask`, `partyCount`, owner `trainerId`, `encounterId` and a `valid`
  magic (0xA5). Slot 0 = `B_TRAINER_OPPONENT_A`, slot 1 = `B_TRAINER_OPPONENT_B`.
- Capture runs at the top of `FreeResetData_ReturnToOvOrDoEvolutions` in `src/battle_main.c`,
  before the engine memsets `gBattleMons` and zeroes the enemy parties. Loss writes the
  snapshot, victory clears only the matching encounter's snapshot, unrelated battles and
  wild/link/frontier/safari battles do nothing.
- `enteredMask` comes from the engine's own `gBattleStruct->partyState[trainer][slot].sentOut`,
  so "never sent out" and "fainted" cannot be confused.
- Restore runs in `DoTrainerBattle` after `CreateNPCTrainerParty` + level scaling and only
  touches entered slots; absolute HP is clamped to the regenerated max HP, 0 HP stays
  fainted, and unentered slots keep their freshly generated state.
- Identity checks: encounter id plus per-slot trainer id must both match, otherwise restore
  fails closed. `EvilEncounter_SetState` clears the snapshot for any resolved state, and
  beginning a NOT_STARTED encounter clears a snapshot belonging to a different encounter.
- New debug special `StorySys_Debug_ValidateEnemySnapshot` returns 0 when the stored
  snapshot is consistent.

**Save-block size audit (Phase 4.5 review).** `sizeof(struct SaveBlock1) == 0x3CD0` and
`sizeof(struct SaveBlock2) == 0xF2C`, identical before and after Phase 4.5 (probe-compiled
against `HEAD` = `ba37600e` and against the working tree). The ELF symbols `gSaveblock1`
(0x3D50) and `gSaveblock2` (0xFAC) are `struct SaveBlock1ASLR` / `SaveBlock2ASLR`, i.e.
the real struct plus the 128-byte (`SAVEBLOCK_MOVE_RANGE`) anti-reordering guard in
`include/load_save.h`. ROM header `saveBlock2Size` = 3884 (0xF2C) at ROM offset 0x188 and
`saveBlock1Size` = 15568 (0x3CD0) at 0x18C in both builds. Do not compare ELF symbol sizes
to `sizeof` directly; they differ by 0x80 by design.

**[done] Phase 6 — 24-bit Renown storage.**
- One unsigned 24-bit value (`STORY_RENOWN_MAX` = 16,777,215): low 16 bits in
  `StorySystemsSave.renown`, high 8 bits in `DnaSamplesSave.reserved[0]`
  (`DNA_SAMPLES_RENOWN_HIGH_OFFSET` = 0x64). No save block grew, no field moved.
- Single API in `src/story_systems.c`: `Renown_Get`, `Renown_Set`, `Renown_Add`,
  `Renown_AddOnce`. Clamping at 0 and the maximum lives only there; nothing else touches
  either half. `Renown_Get`/`Renown_Set` call `DnaSamples_EnsureInit()` before the high
  byte is read or written, so an old save (no DNA magic) gets a zero high byte and a
  reinitialized collection, while a valid save keeps its collection and high byte.
- Script interface: `StorySys_GetRenown` returns the low 16 bits, new
  `StorySys_GetRenownHigh` returns bits 16..23. New debug-only `StorySys_Debug_SetRenown`
  takes low 16 bits in `VAR_0x8004` and the high 8 bits in `VAR_0x8005`.
- Debug "Show story state" prints up to 8 digits, so values above 65,535 display fully.
- Battles still need an mGBA check of the debug display after a save and reload.

**[done] Phase 7 — discovery registration + one-time Renown.**
- `struct DnaSampleSpeciesDef` gained `renownClass` (`DNA_SAMPLE_RENOWN_*`), so
  `src/data/dna_sample_species.h` stays the only classification table. Approved split:
  54 Common (500), 21 Rare (750), 29 Extremely Rare (1,000), Arceus (2,500). Rule for the
  rows not named one by one: Sub-Legendary and Ultra Beast are Common, Mythical is Rare.
- `DnaSamples_RegisterDiscovery(species)` in `src/dna_samples.c` is the only way to
  record a discovery. It rejects species outside the roster, writes the discovery bit
  first and pays `Renown_Add` only when that bit was newly set, so repeated calls, a
  second encounter path and another form cannot pay twice.
- Script interface to `src/battle_setup.c`: `BattleSetup_RegisterScriptedEncounterDiscovery`,
  called by the six scripted-wild start functions (`StartScriptedWildBattle`,
  `StartScriptedDoubleWildBattle`, `StartLatiBattle`, `StartLegendaryBattle`,
  `StartGroudonKyogreBattle`, `StartRegiBattle`). Ordinary wild and trainer battles never
  call it, and a trainer battle flag makes it a no-op.
- Debug: "Show story state" now prints `Discovered: n/105`; new debug specials
  `StorySys_Debug_GetDiscovery` and `StorySys_Debug_RegisterDiscovery` (species in
  `VAR_0x8004`). Remove both specials if the helpers are no longer wanted.
- Tests: 4 new ones in `test/story_systems.c` (classification counts and rewards, one-time
  payout and form sharing, battle-start helper, save-block storage). Battle win/loss/run
  outcomes still need mGBA.

**[done] Phase 8 — special encounters: 10% random spawns, level 100, capture prevention.**
- New `src/special_encounters.c` and `include/special_encounters.h`. One roll per encounter
  attempt out of 10,000: Common 500 (5%), Rare 300 (3%), Extremely Rare 199 (1.99%),
  Arceus 1 (0.01%); the other 9,000 keep the normal encounter. Categories are exclusive,
  and two `STATIC_ASSERT`s pin the 10% / 90% split in
  `include/config/story_systems.h`.
- Species pick is uniform inside the selected category. Arceus is its own one-row
  category, so it cannot receive the Extremely Rare chance. Discovery state is not read,
  so an already discovered species can still spawn.
- Integration point: `TryGenerateWildMon` (land, water, rock smash, Sweet Scent) and
  `FishingWildEncounter` (all rods, Feebas spot) call
  `SpecialEncounters_TrySpawnWildMon` before the normal slot pick. Battle Pike and Battle
  Pyramid are skipped because those facilities replace the created species.
  `TryDoDoubleWildBattle` refuses a special lead, so one attempt never creates two.
- The created species is always level 100. `BattleSetup_PrepareEncounterPokemon`
  enforces it (experience of level 100, stats recalculated, full HP) for every non-scripted
  wild battle start (`DoStandardWildBattle`, `StartRoamerBattle`) and for the six scripted
  start functions. Ordinary wild and trainer Pokémon keep their level.
- Random spawns happen in grass, water, rock smash, Sweet Scent, fishing and the Feebas
  spot. Mass outbreaks and the roamer keep their own species choice but get the level and
  discovery rule above. Battle Pike and Pyramid species are never roster species.
- Capture prevention: `Cmd_handleballthrow` refuses every roster species before the odds
  are computed (Master Ball included) and shows the existing dodge message; the ball is
  not removed in `HandleAction_ThrowBall`. The victory catch path
  (`BS_CatchAfterVictory`) refuses the same species.
- Discovery and Renown: the random spawn calls `DnaSamples_RegisterDiscovery`, so the
  random and scripted paths share the saved one-time bit and reward.
- Debug: Debug > Utilities > Story Systems > "Force special encounter…" (species picker)
  arms the next suitable wild encounter; "Inspect special encounter" shows the forced
  species, class, level rule, catch prevention, discovery state and reward. New debug
  special `StorySys_Debug_ForceSpecialEncounter` (species in `VAR_0x8004`). Remove the two
  menu entries and that special to drop the helpers.
- Tests: 5 new ones (exact rates across all 10,000 rolls, category counts and uniform
  index coverage, random spawn level/reward/repeat, level enforcement, scripted path).
  Real grass/water/fishing spawns, a Master Ball refusal and the debug picker still need
  mGBA.

**[done] DNA Samples UI — Phase A (read-only class helpers).**
- Three read-only helpers in `src/dna_samples.c` / `include/dna_samples.h`, grouped by
  Renown class (`DNA_SAMPLE_RENOWN_*`), not by `DNA_SAMPLE_CATEGORY_*`:
  `DnaSamples_GetClassCount(u8)`, `DnaSamples_GetClassMember(u8, s16)`,
  `DnaSamples_GetClassDiscoveredCount(u8)`. They scan the existing 105-row table and the
  existing discovery bitset. No new table, no save change, no change to registration,
  rewards or classes. An invalid class returns 0 or `SPECIES_NONE`; a negative or
  out-of-range member index returns `SPECIES_NONE`. Members come back in roster order.
- Tests: 3 new ones in `test/story_systems.c` (class counts 54/21/29/1 summing to 105,
  member access and ordering, discovery counts and idempotency). 39/39 pass.

**[done] DNA Samples UI — Phase B (main screen shell).**
- New `src/dna_samples_menu.c` and `include/dna_samples_menu.h`. Entry point
  `CB2_DnaSamplesMenu`; Phase C calls `SetMainCallback2(CB2_DnaSamplesMenu)` after the
  fade and `CleanupOverworldWindowsAndTilemaps()`. Not connected to any menu yet.
- Three standard windows on BG0: header (title, `DISCOVERED n / 105`, `RENOWN n` with
  thousands commas), a four-row `ListMenu` of the Renown classes with `found / total`
  counts, and a footer hint. A shows "Species list coming soon." in the footer; B and
  START fade out and return with `CB2_ReturnToFieldFadeFromBlack`.
- Values come only from `DnaSamples_GetDiscoveredCount`, `DNA_SAMPLE_COUNT`, `Renown_Get`,
  `DnaSamples_GetClassCount` and `DnaSamples_GetClassDiscoveredCount`. No new save data,
  no new graphics, no sprites. About 80 bytes of static EWRAM for the four count strings
  and list items.
- Not viewed in mGBA: the screen has no caller until Phase C.

**[done] DNA Samples UI — Phase C (Start Menu entry).**
- `MENU_ACTION_DNA_SAMPLES` is added at the end of the action enum and only to
  `BuildNormalStartMenu()`: shown when `DnaSamples_GetDiscoveredCount() > 0`, placed after
  DexNav and before Pokémon. Safari, Battle Pike/Pyramid, link, Union Room, multi-partner
  and debug menus are unchanged.
- `StartMenuDnaSamplesCallback` waits for the fade, calls `PlayRainStoppingSoundEffect`,
  `RemoveExtraStartMenuWindows()`, `CleanupOverworldWindowsAndTilemaps()` and then
  `SetMainCallback2(CB2_DnaSamplesMenu)`, the same order as the Pokédex entry.
- The normal menu can now have 10 entries. `sCurrentStartMenuActions` was enlarged from
  9 to 10, and when `sNumStartMenuActions > 9` the menu uses 15-pixel rows starting at
  text top 1 instead of 16-pixel rows at top 9; otherwise the 10th row would fall off
  screen. All other variants keep the old layout.
- The two Phase B static buffers (80 bytes) moved to `EWRAM_DATA` so IWRAM stays at
  85.51%. `CB2_DnaSamplesMenu` is now linked (0x0811968C).
- Not viewed in mGBA yet.

**[done] DNA Samples UI — Phase D (species lists and Start Menu label).**
- The Start Menu window widens to 10 tiles (`left` 19, same right edge) only when the
  menu contains DNA SAMPLES, so the full `DNA SAMPLES` label fits; other Start Menu
  variants keep the old 7-tile window. The old window left only 48 px after the cursor
  column, but the label needs about 65 px.
- Selecting a class opens a species list in the same screen and window set. Entries come
  from `DnaSamples_GetClassMember` in roster order; discovered rows show `GetSpeciesName`
  and the 4-digit National Dex number, undiscovered rows show `??????????` and `----`.
  Four visible rows use the existing ListMenu scrolling, cursor, repeat and sounds;
  `textNarrowWidth` stops long names reaching the Dex column.
- A on a discovered species shows `SPECIES DETAILS COMING SOON.`; an undiscovered one
  shows `NO SAMPLE YET.` in the footer for 120 frames. B from the species list returns to
  the class list with the same class selected; B from the class list returns to the
  field. START fades out from either screen. Only one ListMenu task exists at a time.
- New static EWRAM: 840 bytes for the 105 list items, plus the selected class byte.
  No save data changes. Not viewed in mGBA yet.

**[done] DNA Samples UI — Phase E (species icons and details view).**
- A on a discovered species opens a details view in the same screen and windows: header
  with `GetSpeciesName` and the 4-digit National Dex number, body with one species icon
  and rows for class, first-discovery Renown reward and `DISCOVERED`/`DEFEATED`, footer
  `B: BACK`. The reward is read with `DnaSamples_GetRenownReward` and never awarded.
- One icon only: `LoadMonIconPalettePersonality` loads the selected species' palette and
  `CreateMonIcon` creates its sprite. Leaving details destroys the sprite with
  `FreeAndDestroyMonIconSprite`, frees the icon palette tags with `FreeMonIconPalettes`,
  and resumes the species list at the previous scroll and row.
- Undiscovered species still show `??????????`, `----` and `NO SAMPLE YET.`; the details
  view rejects any species without a discovery bit before it changes state.
- No save or data changes. Not viewed in mGBA yet.

**[done] DNA Samples UI — Phase F (final integration audit).**
- Audited the full DNA Samples data, menu, icon, Start Menu and save paths. No UI or
  data defect was found, so no code was changed in this phase.
- Save blocks, offsets and sizes are unchanged. The menu code only calls read-only getters
  and never registers discoveries or adds Renown. Existing tests cover class counts,
  ordering, hidden-data access, duplicate rewards and save-block storage.
- Known out-of-scope gap: `DnaSamples_MarkDefeated()` has no gameplay caller outside
  tests. The details view correctly displays the stored `defeated` bit, but normal play
  cannot set it yet; wiring defeat registration is outside Phase F scope.

**[done] Three-Trainer Starter System — Phase B (core starter data and ownership).**
- Emerald starter table now gives Turtwig (slot 0), Chimchar (slot 1) and Piplup (slot 2)
  at level 5; FRLG starter macros and selection flow are unchanged.
- New `include/starter_ownership.h` / `src/starter_ownership.c`: line ownership covers
  base species, both evolutions and Ancestral Torterra/Infernape/Empoleon through
  `GetBaseSpecies` and existing form tables. New-system marker is `FLAG_SYSTEM_NEW_SINNOH`
  (`0x21`, formerly `FLAG_UNUSED_0x021`). Marker + valid `VAR_STARTER_MON` is `NEW_SINNOH`;
  marker clear with party/`FLAG_SYS_POKEMON_GET` is `LEGACY_HOENN` (old Treecko/Torchic/
  Mudkip interpretation); everything else fails safe as `UNKNOWN`.
- `BattleSetup_GiveStarter` sets the marker only after starter selection; normal new game
  and quickstart both clear it through `NewGameInitData`/`InitEventData` before selection.
  Updated `IsStarterInParty`, credits base-starter lookup and Petalburg PC starter-type
  dialogue (Sinnoh branch plus preserved legacy Hoenn branch). No save fields or layouts
  changed; rival/third-trainer and Mauville doll updates remain deferred.
- 15 new starter ownership tests pass; Story systems 39/39 and SaveBlock 3/3 pass; main
  Emerald build passes. FireRed full build remains blocked by the unchanged pre-existing
  `src/dna_samples.c` SaveBlock1 size assertion; Phase B FireRed objects and shared map
  scripts compile cleanly. Not hand-played in mGBA.

**[done] Three-Trainer Starter System — Phase C (character graphics: Red, Blue and Leaf).**
- Male player uses Red and female player uses Leaf for normal walk/run, Mach Bike, Surf,
  fishing, field moves/interactions, VS Seeker and reflections. Approved fallbacks:
  Acro Bike = Brendan/May Acro Bike, Underwater = Brendan/May Underwater, Watering =
  Brendan/May Watering. Red/Green graphics, palettes and reflection entries are now
  available in Emerald while FRLG guards still protect the rest. Isolated
  `sAnimTable_RedLeafNormal` uses the FRLG run animations for Red/Green normal sprites.
- Rival is always Blue (normal and bike fallback), with Brendan fallbacks for unsupported
  special movement states; old gender branches were removed. Rival name, story behavior,
  parties, trainer IDs and encounter scripts are unchanged; rival house objects updated.
- New `include/character_identity.h` / `src/character_identity.c` provides reusable player,
  rival and third-trainer identity mapping (male player → Leaf, female player → Red) without
  adding NPCs or map appearances.
- `PARTNER_RIVAL` uses the isolated `GetPartnerTrainerPic` helper with temporary safe male
  back portrait `TRAINER_PIC_BRENDAN`; rescue mechanics and party data unchanged.
- Verification: 6/6 Character identity tests; 15 changed FireRed objects compile; Emerald
  build passes. Full FireRed build still blocked by pre-existing `src/dna_samples.c`
  SaveBlock1 size assertion. No save fields or layouts changed. Not hand-played in mGBA;
  visual behavior and animations remain unverified on hardware/emulator.

## 1. Phase 4 work still missing

- **[done] Rival is a visible character.** Petalburg Woods now has a rival object
  (`OBJ_EVENT_GFX_VAR_0`, `FLAG_HIDE_PETALBURG_WOODS_RIVAL`) and `StoryRivalArrive`
  spawns it on the corridor, walks it to the player and faces the player. Both routes
  call it, and `StoryResetActors` puts the grunt and the DEVON researcher back on their
  ground tiles before every scene. The friendly loss now starts the 2-vs-1 battle in
  the same scene instead of ending on a message.
- **[done] Rival partner and assisted battle.** `PARTNER_RIVAL` (2) is added in
  `src/data/battle_partners.party` (Taillow, Treecko, Ralts, levels 15–16). Petalburg
  Woods reads the encounter state after `StorySys_BeginEncounter`: when it is
  `EVIL_ENC_SOLO_LOST` the scene runs `multi_2_vs_1 … PARTNER_RIVAL` instead of the solo
  battle, and a win calls `StorySys_CompleteEncounter` with `EVIL_OUTCOME_ASSISTED`.
  The grunt's trainer flag is set in both win paths, so Renown is paid once.
  Debug entry **Utilities… → Story Assisted Battle** resets encounter 1 and starts the
  same battle; `StorySys_Debug_ResetEncounter` clears the state, the reward bit and the
  pending snapshot (Renown and friendship stay).
- **[done] Bad-friendship capture branch with a cell.** A loss with a band below Friendly
  no longer whites out. The grunt gloats, the encounter completes with
  `EVIL_OUTCOME_CAPTURE` (Renown floored at 0), and the player warps into a fenced holding
  pen on the new `MAP_PETALBURG_WOODS_CELL` map. That scene shows the player behind the
  bars, the guard taunting, the rival arriving and beating the guard, then mocking the
  player. The rival hands over the Great Ball and the Rustboro lead so the rewards are
  kept, heals the party and warps the player to Petalburg City Pokémon Center. The new
  map is appended to the Dungeons group and does not move any existing map number. Debug
  menu → Story Systems → "Reset Petalburg encounter" makes the scene replayable. Needs an
  mGBA check.
- **[partial] Retry flow.** A solo loss records `EVIL_ENC_SOLO_LOST` and the trigger var
  is left at 0, so walking into the Petalburg Woods trigger again re-enters the scene and
  offers the assisted battle. There is still no `ON_TRANSITION` prompt and no
  `EVIL_ENC_RIVAL_BATTLE_PENDING/LOST` handling; the loss branch records
  `EVIL_ENC_SOLO_LOST` again so the player can keep retrying.
- **[decide] Rival help cutoff.** Currently `FRIENDSHIP_BAND_FRIENDLY` (60). Confirm this
  is the intended cutoff rather than a separately tuned number.
- **[verify] Visual presentation.** The rival object, the actor reset, the direct
  2-vs-1 transition and the fenced cell map have not been viewed in mGBA. The cell layout
  uses the secret-base fence metatiles on grass; confirm the bars read as a cage and that
  the player is visible behind them.
- **[verify] Loss path in both bands.** `StorySys_EnableLossScene` now arms the no-whiteout
  flag before the solo battle whatever the band, so both loss branches run on the field.
  The good branch clears the flag in `StorySys_EncounterLost`; the capture branch clears it
  in `StorySys_CompleteEncounter`. Neither path has been viewed in an emulator.
- **[verify] `call_if_ge` / `goto_if FALSE` semantics in the Petalburg scene** are correct
  by inspection (`checktrainerflag` sets `comparisonResult`), not by running the game.

## 2. Blocking design decisions

- **[done] D8 — save space for later phases.** Resolved by loading both free regions with
  fixed-size payloads: the 52-byte `SaveBlock1` filler now holds `StorySystemsSave` and the
  104-byte `Pokedex` filler holds `DnaSamplesSave` (14 B discovered + 14 B defeated bitsets,
  64 B enemy snapshot, 4 B reserved). Both save blocks are still full; the next persistent
  field needs a repack or an explicit format break.
- **[decide] D15 — per-character starting friendship.** All characters start at 50.
- **[decide] D9 — tracker display of undiscovered species.** `???` vs omitted.
- **[decide] D10 — Ultra Beasts / Paradox in the legendary set?**
- **[done] D11 — two designated trainers in one double battle: one encounter or two?**
  One encounter. Rows share an `encounterId`; the debug double battle arms it through
  `VAR_0x8004`/`VAR_0x8005` and both opponents resolve to the same id.
- **[decide] D12 — does capture destroy items/money, or only Renown?**
- **[decide] D13 — can Admins/Commanders/Leaders trigger the capture branch?**
- **[done] D14 — can a COMPLETED encounter be replayed?** No. `EvilEncounter_IsResolved()`
  gates begin/complete, so a resolved encounter cannot be re-entered; the reward bit is not
  the only guard.
- **[done] Boss Renown row.** Set to 100 solo / 80 assisted / 50 capture in
  `include/config/story_systems.h`; verified in the built table (`6400 5000 3200`).

## 3. Known limitations in shipped code

- **[verify] One-shot guard flags must be allocated.** `Friendship_AddOnce` /
  `Renown_AddOnce` reject `0`, temp and daily flags, but scenes still need named permanent
  flags from the `FLAG_UNUSED_0x8xx` pool. No story scenes use them yet.
- **[done] `FREE_EXTRA_SEEN_FLAGS_SAVEBLOCK1` / `..._SAVEBLOCK2` must stay `FALSE`.**
  Both fillers are consumed unconditionally and both are guarded by `STATIC_ASSERT` in
  `src/story_systems.c` / `src/dna_samples.c`.
- **[done] All-zero block is no longer the "uninitialised save" sentinel.** Magic + version
  (`0x31414E44`, 1) in `DnaSamplesSave`; the story block uses the same lazy-init pattern.
- **[verify] Old-save migration is untested.** The magic/version path, the cleared active
  encounter id, and `DnaSamples_DebugValidate` have not been run in an emulator.
- **[build] DNA Samples item is not obtainable and uses a placeholder icon**
  (`gItemIcon_DNASplicers`); no UI or award path exists yet (deliberately out of Phase 4.5).
- **[build] The DNA Samples Key Item has no description text of its own** beyond the
  placeholder entry in `src/data/items.h`.
- **[verify] `Renown_AwardEncounter` marks the reward paid even if the amount is 0**
  (boss solo). Intentional, but means the bit is consumed for a zero payout.
- **[verify] Gameplay is still untested.** The C logic now runs in the mGBA test core
  (`make check TESTS="Story systems"`, 23 tests), but no hand-played save has exercised
  the Petalburg scene, the assisted multi battle, the debug double battle or the Phase 5
  capture/restore in a real battle. See `docs/MGBA_TEST_CHECKLIST.md`.
- **[verify] Snapshot capture only runs for non-link trainer battles.** Frontier, safari,
  eReader, Trainer Hill and catch-tutorial battles are excluded by battle type; roamers are
  not designated encounters so they never match.
- **[build] No retry gameplay exists yet.** Phase 5 only records and restores the enemy
  state; nothing yet starts the rival-assisted battle or re-enters the encounter.

## 4. Content/resources still missing

- **[build] More designated encounters** — Admins/Commanders/Leaders/Bosses need rows.
- **[build] Partner entries** — a rival partner in `battle_partners.party` and any others
  used by assisted battles.
- **[build] Prison/cell map** (Phase 6) with warp back to the last Pokémon Center,
  hidden rival object and `ON_TRANSITION` resume script.
- **[build] Collection items.** `ITEM_RAINBOW_WING` / `ITEM_SILVER_WING` do not exist;
  `ITEM_ADAMANT_ORB` / `ITEM_GRISEOUS_ORB` do. New items need ids, `ItemInfo`, icons,
  palettes, and `POCKET_KEY_ITEMS` capacity planning (30 slots vs ~100+ species).
- **[build] Legendary habitat table** (Phase 10) and per-species rarity tiers.
- **[build] Victory-reward table entries** — empty until rewards are designed.
- **[build] Tracker UI** (Phase 12).

## 5. Phase 3 caveats (still true)

- **[done] Scaling really changes the level.** The first version set `MON_DATA_LEVEL`
  and then called `CalculateMonStats`, which derives the level from experience and wrote
  the old level back, so scaling was a no-op. It now writes the experience for the target
  level first. Covered by the automated suite.
- **[verify] Levelling rewrites stats, not movesets or IVs.** Scaled trainers keep the
  moves, IVs and EVs authored for their original level. Author designated trainers near
  the intended tier, or add move re-selection later.
- **[verify] Level-100 clamp** makes very high-level parties produce level-100 grunts
  before the sixth badge (`highest + 2` clamped). Accepted rule, worth checking.
- **[done] Scaling no longer decides the final enemy HP.** It still sets full HP after
  recalculating stats, but `EnemySnapshot_TryRestore` layers the saved condition on top in
  `DoTrainerBattle`; do not move the restore before the scaling call.
- **[verify] Partner slot in a double battle is scaled to the designated encounter's
  level** even when it is a different trainer with a different rank.

## 6. Phase 5+ implementation warnings

- **[done] Enemy HP/status snapshot.** HP is stored **absolute** (u16, clamped on restore):
  a percentage would round a 1 HP survivor to 0 and would shift when the scaling target
  changes. `enteredMask` uses `partyState[].sentOut`, so "never sent out" ≠ "fainted".
- **[done] Rebuild party before applying the snapshot** — restore happens in
  `DoTrainerBattle` after `CreateNPCTrainerParty` and `EvilEncounter_ScaleOpponentParties`.
- **[build] PP is not persisted.** A retry keeps the PP the regenerated party was authored
  with; add PP only if gameplay needs it, and note the 4 remaining reserved bytes are not
  enough (6 PP × 4 moves × 2 opponents would need a repack).
- **[build] `B_RESET_FLAGS_VARS_AFTER_WHITEOUT` is `TRUE`.** Never store encounter state,
  friendship or Renown in battle flags/vars.
- **[build] Legendaries must never spawn in double wild battles** — the capture gate is
  battle-wide.
- **[build] Exclude legendaries from Safari encounters**; the Safari flow has its own
  ball counters.
- **[build] `setwildbattle` can author any level.** Add a debug assertion so a legendary
  scripted below level 100 fails loudly.

## 7. Verification backlog

- **[verify] Phase 4 good branch (mGBA):** friendship < 60 → normal whiteout; friendship
  ≥ 60 → loss plays the rescue scene, heals, records `EVIL_ENC_SOLO_LOST`, and
  `VAR_STORY_ACTIVE_ENCOUNTER` (`0x40DB`) clears.
- **[verify] Renown once-only:** win the Petalburg grunt twice via a debug trainer-flag
  reset; second win must not add Renown again.
- **[verify] Encounter state survives save/load** (`StorySys_GetEncounterState`).
- **[verify] Band thresholds** at 19/20/39/40/59/60/79/80/100; Renown floor at 0.
- **[verify] Level scaling** before/after the 6th badge, level-100 clamp, and the debug
  double battle (both parties scaled, player's partner untouched).
- **[verify] Followers + partner battles:** test with `FNPC_ENABLE_NPC_FOLLOWERS` on/off;
  `CB2_EndTrainerBattle` has follower-specific party restore.
- **[verify] Confirm the same trainer regenerates an identical party** across attempts
  (CRC-based `GeneratePartySeed`): the snapshot restores HP/status by party slot, so a
  different species order would attach saved HP to the wrong Pokémon.
- **[verify] Phase 5 snapshot:** lose the Petalburg grunt, save and reload, then retry —
  damaged enemies keep HP/status, fainted ones stay fainted, unentered ones are untouched,
  and a win clears the pending snapshot.
- **[verify] Snapshot isolation:** a second designated encounter must not restore the first
  encounter's enemy state; an ordinary trainer loss in between must leave it pending.
- **[verify] `StorySys_Debug_ValidateEnemySnapshot` returns 0** after a capture and after a
  restore (no script calls it yet).
- **[done] Automated tests** for pure logic (band lookup, clamping, level formula,
  state packing across byte boundaries, reward idempotency) using the existing `test/`
  runner: 23 tests in `test/story_systems.c`, all passing on the mGBA test core with
  `make check TESTS="Story systems"`.
- **[done] Manual test hooks.** Debug menu → Utilities → Story Systems: set the rival's
  friendship to 60 or 50, and print friendship, Renown, both encounter states and the
  pending snapshot. Debug menu → Utilities also has **Story Assisted Battle**, which
  resets encounter 1 and starts the rival-assisted 2-vs-1 battle. Steps for the
  hand-played checks are in `docs/MGBA_TEST_CHECKLIST.md`.

## 8. Tooling notes

- Builds must run inside WSL:
  `wsl.exe -d FedoraLinux-45 -- bash -lc 'cd /home/KTanishq/Pokemon-Project/pokeemerald-expansion && make -j8'`
  (Git Bash over the UNC path cannot use the Linux toolchain).
- `git status` fails from this mount with "dubious ownership"; do not change global
  git config without the user's approval.

## 9. Cinematic framework (prototype)

- **[done] Reusable script macro layer.** `asm/macros/cinematics.inc` (scene begin/end,
  hardware fades, white flash, camera shake, actor spawn/despawn, movement, sparkle,
  camera pan) and shared subroutines in `data/scripts/cinematics.inc`, included globally
  from `data/event_scripts.s`. No C, no new save fields, no new task/sprite allocation.
- **[done] Littleroot prototype.** Researcher at (17,15); an Infernape object event is
  spawned from a hide flag, walks two tiles, plays its cry with sparkle + flash/shake,
  then despawns. Gate flag `FLAG_CINEMATIC_PROTOTYPE_DONE`; actor hide flag
  `FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON` (both reused unused slots). The message-free reset
  label `LittlerootTown_EventScript_ResetCinematicPrototype` is shared by the debug menu
  and the test.
- **[done] Automated tests.** `test/cinematics.c`, 3 tests: flag independence, scripts
  have effects, once-only gate + reset re-arm. `make check TESTS="Cinematics"` 3/3 pass.
- **[done] Build.** `make -j8` exit 0. ROM 80.77%, EWRAM 86.59%, IWRAM 85.51%.
- **[verify] Hand play (mGBA):** fades, narration, reveal, cry and shake look correct; the
  player regains control; the sequence does not repeat; save/reload preserves completion;
  the debug reset replays it. Steps are in `docs/tutorials/cinematics.md` §6.
- **[build] Skip support** is not implemented (no script-level input polling); keep scenes
  short. Palette grading, crossfades and full-screen video are intentionally out of scope.
- **[decide] Promote the prototype** into the first real starter/Ancestral Resonance scene
  only after the hand-play check, reusing the same macros and flags.
