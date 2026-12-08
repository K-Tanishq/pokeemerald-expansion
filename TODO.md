# TODO — open items for the story systems

Tracks every gap, pending decision and known caveat from the audit and from Phases 1–4.
The full design rationale lives in the blueprint document
*ROM Hack Systems Blueprint — Friendship, Renown, Evil-Org Encounters, Legendaries*
(artifact `01a251b2-080e-72fe-817e-fc1e354ace94`).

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

**Save-block size audit (Phase 4.5 review).** `sizeof(struct SaveBlock1) == 0x3CD0` and
`sizeof(struct SaveBlock2) == 0xF2C`, identical before and after Phase 4.5 (probe-compiled
against `HEAD` = `ba37600e` and against the working tree). The ELF symbols `gSaveblock1`
(0x3D50) and `gSaveblock2` (0xFAC) are `struct SaveBlock1ASLR` / `SaveBlock2ASLR`, i.e.
the real struct plus the 128-byte (`SAVEBLOCK_MOVE_RANGE`) anti-reordering guard in
`include/load_save.h`. ROM header `saveBlock2Size` = 3884 (0xF2C) at ROM offset 0x188 and
`saveBlock1Size` = 15568 (0x3CD0) at 0x18C in both builds. Do not compare ELF symbol sizes
to `sizeof` directly; they differ by 0x80 by design.

## 1. Phase 4 work still missing

- **[build] Rival is not a visible character yet.** The rescue is dialogue-only; no rival
  object exists on the Petalburg Woods map. Needs a map object with
  `Common_EventScript_SetupRivalGfxId`, movement and band-variant dialogue, or a dedicated
  scene map.
- **[build] No partner double battle.** Only `PARTNER_STEVEN` exists
  (`src/data/battle_partners.party`). A rival partner entry (`PARTNER_RIVAL`) plus a
  `multi_2_vs_1` script is required before the assisted branch can be played.
  `EVIL_OUTCOME_ASSISTED` is implemented in C but never awarded.
- **[build] No retry flow / save resume.** `EVIL_ENC_SOLO_LOST` is recorded but nothing
  reads it: no `ON_TRANSITION` re-entry, no re-invitation, no `RIVAL_BATTLE_LOST` handling.
- **[decide] Rival help cutoff.** Currently `FRIENDSHIP_BAND_FRIENDLY` (60). Confirm this
  is the intended cutoff rather than a separately tuned number.
- **[verify] Loss path runs only with the flag armed.** A low-friendship loss whites out
  and `StorySys_EndEncounterIfLostTo` clears the active encounter — this relies on the
  script never resuming, which is true for `CB2_WhiteOut` but untested in an emulator.
- **[verify] `call_if_ge` / `goto_if FALSE` semantics in the Petalburg scene** are correct
  by inspection (`checktrainerflag` sets `comparisonResult`), not by running the game.

## 2. Blocking design decisions

- **[done] D8 — save space for later phases.** Resolved by loading both free regions with
  fixed-size payloads: the 52-byte `SaveBlock1` filler now holds `StorySystemsSave` and the
  104-byte `Pokedex` filler holds `DnaSamplesSave` (14 B discovered + 14 B defeated bitsets,
  71 B reserved). Phase 5's HP snapshot still needs a home: either the `DnaSamplesSave`
  reserved bytes (as a sub-struct) or a repack — decide before writing it.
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
- **[verify] Nothing has been tested in an emulator**, at any phase.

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

- **[verify] Levelling rewrites stats, not movesets or IVs.** Scaled trainers keep the
  moves, IVs and EVs authored for their original level. Author designated trainers near
  the intended tier, or add move re-selection later.
- **[verify] Level-100 clamp** makes very high-level parties produce level-100 grunts
  before the sixth badge (`highest + 2` clamped). Accepted rule, worth checking.
- **[verify] Scaling restores full HP on every attempt.** Correct until Phase 5 replaces
  it with a saved snapshot; do not remove without wiring the snapshot.
- **[verify] Partner slot in a double battle is scaled to the designated encounter's
  level** even when it is a different trainer with a different rank.

## 6. Phase 5+ implementation warnings

- **[build] Enemy HP/status snapshot must store HP as a percentage**, not absolute HP,
  and include an "entered battle" bitmask so "never sent out" ≠ "fainted".
- **[build] Rebuild party before applying the snapshot** — `CreateNPCTrainerParty` zeroes
  it, so the snapshot is applied after generation *and* after level scaling.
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
  (CRC-based `GeneratePartySeed`) before relying on HP deltas.
- **[build] Automated tests** for pure logic (band lookup, clamping, level formula,
  state packing across byte boundaries, reward idempotency) using the existing `test/`
  runner.

## 8. Tooling notes

- Builds must run inside WSL:
  `wsl.exe -d FedoraLinux-45 -- bash -lc 'cd /home/KTanishq/Pokemon-Project/pokeemerald-expansion && make -j8'`
  (Git Bash over the UNC path cannot use the Linux toolchain).
- `git status` fails from this mount with "dubious ownership"; do not change global
  git config without the user's approval.
