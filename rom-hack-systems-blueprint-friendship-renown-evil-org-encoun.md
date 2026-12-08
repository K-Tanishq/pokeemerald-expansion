# ROM Hack Systems Blueprint
### pokeemerald-expansion — architecture audit and implementation plan

**Status:** planning only. No repository files were modified.
**Audit method:** every claim below was checked against source in this workspace. Items I could not verify are explicitly marked **UNVERIFIED**.
**Project rules applied:** `AGENTS.md` / `.clinerules` / `docs/AGENTS.md` (verify before editing, `gSpeciesInfo[]` is the single species table, config lives in `include/config/`, C89/GBA constraints, LF line endings, `make -j$(nproc)` must pass with 0 errors before any task is called complete).

---

## 1. Executive Summary

### 1.1 What the engine already gives us (verified)

Three of the hardest-looking requirements are already supported by first-class mechanisms, which changes the shape of the whole plan:

| Requirement | Existing mechanism | File |
|---|---|---|
| Suppress blackout so a script can continue after a loss | `B_FLAG_NO_WHITEOUT` | `include/config/battle.h:293` |
| Make Poké Balls unusable **before** a throw animation | `WE_FLAG_NO_CATCHING` gate inside `GetBallThrowableState()` | `include/config/wild_encounter.h:16`, `src/item_use.c:1128` |
| Player + rival vs one trainer, with a real AI partner party | `BattleSetup_StartMultiBattle` + `gPartnerTrainerId` + `multi_2_vs_1` macro | `src/battle_setup.c:352`, `asm/macros/battle_frontier/battle_tower.inc:100` |
| Encounter records that already de-duplicate alternate forms | `GetSetPokedexFlag` keyed by `natDexNum` | `src/pokedex.c:4487`, `src/pokemon.c:4700` |
| Deterministic enemy parties (same mons every attempt) | `GeneratePartySeed` = CRC32(trainer) ^ player OTID | `src/trainer_util.c:12` |

### 1.2 The real constraint: save space, not code

The GBA save budget is nearly exhausted, and that drives nearly every design decision here.

- `SaveBlock1` spans 4 sectors × 3968 B = **15,872 B** (`include/save.h`). The linker map places `gSaveblock1` at `0x0200fec4` and `gSaveblock2` at `0x02013c14` → **≈ 15,696 B used, ≈ 176 B free**.
- `SaveBlock2` is `sizeof = 0xF2C` = **3,884 B** of a 3,968 B sector → **≈ 84 B free**.
- `SaveBlock3` is the "spare" area: 116 B × 14 sectors = **1,624 B** (`SAVE_BLOCK_3_CHUNK_SIZE`, `NUM_SECTORS_PER_SLOT` in `include/save.h`), enforced by `STATIC_ASSERT(sizeof(struct SaveBlock3) <= ...)` in `src/save.c:80`.
- `include/config/save.h` documents the *reclaimable* totals: **2,516 B in SaveBlock1** and **1,274 B in SaveBlock2**, via `FREE_*` switches that compile whole feature structs out.

Consequences:

1. All new persistent data must be tiny (**tens to low hundreds of bytes**) and go into `SaveBlock3` or into space reclaimed with a `FREE_*` switch.
2. "One Key Item per Legendary/Mythical" as an inventory item does not fit: the Key Items pocket has **30 slots** (`BAG_KEYITEMS_COUNT` in `include/global.h:143`), while **148 species entries** carry a legendary/mythical flag. This needs a design decision (see §13).
3. Any change to the size or order of a save struct invalidates existing save files — this engine has no save-format version field. **UNVERIFIED:** whether `src/load_save.c` tolerates shifted `SaveBlock3` chunk sizes; assume it does not.

### 1.3 Recommended architecture in one paragraph

Keep the **story logic in event scripts** (they can branch on vars, warp, heal, animate NPCs and start the partner battle), and put **only the state that the engine must enforce in C**: a compact save struct, a trainer→encounter table, level scaling at party-creation time, an HP/status/PP delta snapshot for the active evil-org encounter, a legendary species classifier plus record hooks in `CreateWildMon` / `CreateScriptedWildMon` and the two battle-end callbacks, and a capture gate driven by the existing `WE_FLAG_NO_CATCHING` flag. Renown ("Fame") replaces the requested name to avoid colliding with the existing Fame Checker (`src/fame_checker.c`).

---

## 2. Confirmed Gameplay Rules (as specified) vs. Open Decisions

### 2.1 Confirmed by the request (treated as requirements)

- Friendship per character, 0–100, bands Hostile/Unfriendly/Neutral/Friendly/Best Friend, no passive decay.
- Renown 0+, never negative, awarded/deducted once per designated evil-org encounter only; rank table Grunt/Admin/Commander/Leader with independent vs. rival-assisted vs. capture-penalty values.
- Evil-org consequences apply **only** to designated organisation trainers; never route trainers, Gym Leaders, Elite Four, Champion, or friendly rival battles.
- Good relationship + solo loss → rival arrives, heals, partner double battle; enemy team HP/status persists across retries and across Pokémon Center visits and save/load.
- Bad relationship + solo loss → real capture scene, rival wins independently, mocks, heals, sends player to a Pokémon Center; encounter then permanently completed; one Renown penalty, floored at 0.
- Main boss: always a joint fight; bad-relationship branch starts with a capture/rescue; no negative Renown; Leader-tier reward once.
- Per-encounter identity and duplicate-reward protection.
- Enemy levels scale from the highest party level, with the pre-6th-badge and post-6th-badge formulas given, clamped 1–100.
- Legendary/Mythical: always level 100, completely uncatchable, rare wild appearances plus static events, Groudon/Kyogre/Rayquaza exempt from wild spawns until their event allows it.
- Separate "encountered" and "defeated" species records, form-deduplicated, with a one-time discovery item and a separate, configurable victory reward.
- A tracker UI showing totals.

### 2.2 Decisions I recommend, but which are yours to confirm

| # | Question | Recommendation |
|---|---|---|
| D1 | How many "important characters" need friendship? | Fixed enum of 8–16 characters (16 bytes). Do not scale to arbitrary NPCs. |
| D2 | Friendship bands configurable? | Put the five thresholds in one config header as a `u8` table; keep the *values* as you proposed (19/39/59/79) so they are one-line tunable. |
| D3 | Is the friendship number visible? | Hidden by default; expose bands only, through one optional NPC ("how does X feel about you?"). Never show raw numbers in a normal menu. |
| D4 | What is the capture "cutoff"? | One config value (`EVIL_ORG_RIVAL_HELP_MIN_FRIENDSHIP`, suggested 60 = "Friendly"), checked in one C helper used by every branch. |
| D5 | Which Key Item per legendary? | **Not** one per species. See §13 — propose ~20 lore items for species that have them, and a single "collection record" bitfield for all species. |
| D6 | Victory rewards | Ship the *table* with all entries empty; fill per species later. |
| D7 | Trap for repeated Renown on the same grunt | Encounter-completed bit, checked before any award. |

**Design gap I am flagging rather than deciding:** the request says friendship must not be farmable, but does not say whether a *single* story interaction may be re-applied after a reload. Recommendation: every friendship change is applied inside a script guarded by a one-shot flag, and the C setter is *idempotent by encounter/flag key*, not by call count.

---

## 3. Repository Architecture Findings

### 3.1 Save data

- `struct SaveBlock2` — `include/global.h:624`, ends `sizeof=0xF2C`. Contains player data and `struct Pokedex pokedex` at `0x18`.
- `struct SaveBlock1` — `include/global.h:1120`. Relevant members:
  - `struct Bag bag` at `0x560`; `struct Bag` = `items[30] + keyItems[30] + pokeBalls[16] + TMsHMs + berries` (`include/global.h:1100`-ish, capacities from `include/global.h:142-144`).
  - `u8 flags[NUM_FLAG_BYTES]` at `0x1270`, `u16 vars[VARS_COUNT]` at `0x139C`.
  - `u8 dexSeen[NUM_DEX_FLAG_BYTES]`, `u8 dexCaught[NUM_DEX_FLAG_BYTES]` — the Pokédex bitfields.
- `struct SaveBlock3` — `include/global.h:272`. Optional payloads: `fakeRTC` (if `OW_USE_FAKE_RTC`), `NPCFollower` (if `FNPC_ENABLE_NPC_FOLLOWERS`), `itemFlags`, `dexNavSearchLevels[NUM_SPECIES]` (if `USE_DEXNAV_SEARCH_LEVELS`), `dexNavChain`, apricorn trees, Safari state.
- `include/config/dexnav.h:5` warns that `USE_DEXNAV_SEARCH_LEVELS` "POSSIBLY EXCEEDS SAVEBLOCK SPACE! REQUIRES 1 BYTE PER SPECIES" and is `FALSE`. This is concrete evidence that 1 byte/species does not fit: `NUM_SPECIES = SPECIES_EGG` = **1701** (`include/constants/species.h:1701`) vs. 1,624 B total.
- Size check helpers already exist for testing: `CheckSaveBlock1Size`, `CheckSaveBlock2Size`, `CheckSaveBlock3Size` in `src/debug.c:1870+`.

### 3.2 Flags and variables

- Trainer defeat flags are implicit: `TRAINER_FLAGS_START = 0x500`, `TRAINER_FLAGS_END = TRAINER_FLAGS_START + MAX_TRAINERS_COUNT - 1`; `FlagGet(TRAINER_FLAGS_START + trainerId)` is wrapped by `HasTrainerBeenFought()` (`src/battle_setup.c:1433`), with `SetTrainerFlag` / `ClearTrainerFlag` right below. Script commands exist: `ScrCmd_settrainerflag`, `ScrCmd_cleartrainerflag`, `ScrCmd_checktrainerflag` (`src/scrcmd.c:2455+`).
- `SetBattledTrainersFlags()` is called **only on victory** (`src/battle_setup.c:1418, 1644, 1664, 2174`). This is exactly the behaviour the retry system needs: a lost attempt does not consume the encounter.
- `SYSTEM_FLAGS` begins at `0x860`; `DAILY_FLAGS_START` near `0x920`. **124 unused saved flags** match `FLAG_UNUSED_0x8xx / 0x9xx`, and **29 unused vars** (`VAR_UNUSED_0x4xxx` / `VAR_GIFT_UNUSED_*`) are free. These are enough for scene gating but *not* for per-species bitfields.

### 3.3 Battle outcome and blackout

- `CB2_EndTrainerBattle` (`src/battle_setup.c:1581`): on defeat it whites out **unless** `CurrentBattlePyramidLocation() != PYRAMID_LOCATION_NONE`, `InTrainerHillChallenge()`, **or `FlagGet(B_FLAG_NO_WHITEOUT)`**, in which case it returns to the field and continues the script.
- `B_FLAG_NO_WHITEOUT` (`include/config/battle.h:293`) is documented in-repo: *"If this flag is set, the player can not white out against Trainers. Please note that the party is not healed automatically!"*
- It is cleared on map load (`src/overworld.c:462`), so it does not leak into later battles.
- There is also a battle-script opcode `BS_JumpIfNoWhiteOut` (`src/battle_script_commands.c:7642`) for battle-script-level branching.
- `CB2_WhiteOut` lives in `src/overworld.c:1959`; `SetCB2WhiteOut` is exposed as a script special (`src/post_battle_event_funcs.c:82`).

**Implication:** the "good relationship" branch needs **no C blackout interception at all**. Set the flag before the battle; on loss the script resumes and can play the whole rival scene.

### 3.4 Trainer battles, parties, scaling

- `struct Trainer` (`include/data.h:127`) with `const struct TrainerMon *party`, `partySize:3`, `trainerClass`, `battleType`. `struct TrainerMon` (`include/data.h:65`) has `u8 lvl`.
- `extern const struct Trainer gTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT]` and `GetTrainerStructFromId()` (`include/data.h:220, 281`) — **every trainer exists once per difficulty**. Any per-trainer table must key on trainer ID, not on a pointer into `gTrainers`.
- Party construction: `DoTrainerBattle` (`src/battle_setup.c:495`) → `CreateNPCTrainerParty(&gParties[B_TRAINER_OPPONENT_A][0], ...)` → `CreateNPCTrainerPartyFromTrainer` (`src/battle_setup.c:2243`) → `MakeTrainerGenerator` / `DoTrainerPartyPool` / `GenerateMonFromTrainerMon` (`src/trainer_util.c:123`), which calls `CreateMon(mon, species, trainerMon->lvl, ...)`.
- `CreateNPCTrainerPartyFromTrainer` begins with `ZeroPartyMons(party)`, so the opponent party is rebuilt from scratch every battle. **Any HP persistence must be captured and replayed around this call.**
- Partner: `BattleSetup_StartMultiBattle` (`src/battle_setup.c:352`) sets `BATTLE_TYPE_DOUBLE | BATTLE_TYPE_MULTI | BATTLE_TYPE_INGAME_PARTNER | BATTLE_TYPE_TRAINER`, uses `TRAINER_BATTLE_PARAM.opponentB = 0xFFFF` for 2-vs-1, and `FillPartnerParty(gPartnerTrainerId)`. Script side: `setmultitrainerbattle` + `multi_do MULTI_BATTLE_2_VS_1` (macro in `asm/macros/battle_frontier/battle_tower.inc:124`).
- Live battle party array: `extern struct Pokemon gParties[MAX_BATTLE_TRAINERS][PARTY_SIZE];` (`include/pokemon.h:730`), accessed by `GetTrainerParty()` (`include/battle.h:1134`).

### 3.5 Capture flow

- Battle menu path: `ItemUseInBattle_BagMenu` → `CannotUseItemsInBattle` → case `EFFECT_ITEM_THROW_BALL` → `GetBallThrowableState()` (`src/item_use.c:1128`). That function returns `BALL_THROW_UNABLE_DISABLED_FLAG` when `FlagGet(WE_FLAG_NO_CATCHING)` or `!IsAllowedToUseBag()`. The item message is shown and **no ball is thrown**.
- `IsAllowedToUseBag()` (`src/battle_util.c:11123`) is driven by `VarGet(B_VAR_NO_BAG_USE)` and already returns false in trainer battles for `NO_BAG_AGAINST_TRAINER`.
- Engine-level fallback: `Cmd_handleballthrow` (`src/battle_script_commands.c:5901`) rejects trainer/ghost battles; a legendary-specific branch can be added here so that no future item or script can bypass the rule.
- Ball items are all `EFFECT_ITEM_THROW_BALL` in `src/data/items.h` (Poké/Great/Ultra/Master + many more), so one central gate covers "any future ball type".

### 3.6 Wild encounters

- Tables are authored in `src/data/wild_encounters.json` and generated into headers by `tools/wild_encounters/wild_encounters_to_header.py`; runtime structs are `struct WildPokemon { minLevel, maxLevel, species }` and `struct WildPokemonHeader` (`include/wild_encounter.h`).
- Encounter selection: `TryGenerateWildMon` (`src/wild_encounter.c:513`) picks a slot, then `ChooseWildMonLevel` (`:374`), then `CreateWildMon` (`:499`), which does `ZeroEnemyPartyMons()` + `CreateMonWithIVs(..., level, ...)` + `GiveMonInitialMoveset`.
- Scripted/static: `setwildbattle species, level, item` → `ScrCmd_setwildbattle` (`src/scrcmd.c:2486`) → `CreateScriptedWildMon` / `CreateScriptedDoubleWildMon` (`src/script_pokemon_util.c:124,142`); `dowildbattle` → `BattleSetup_StartScriptedWildBattle`.
- **Do not** implement rare legendaries as ordinary 1/12 table slots — that yields ~8% encounter rates, not "extremely rare".

### 3.7 Records, species classification, items

- Legendary flags are per-species bitfields in `struct SpeciesInfo`: `isRestrictedLegendary`, `isSubLegendary`, `isMythical`, `isUltraBeast`, `isParadox` (`include/pokemon.h:474-478`). There is **no single "isLegendary" flag** — the request's suspicion is correct.
- Measured in this repo: **53** entries with `isRestrictedLegendary = TRUE`, **57** with `isSubLegendary`, **38** with `isMythical` = 148 flag instances. Forms (e.g. Deoxys forms, Primal/Mega entries) also carry flags, so the true species count must be de-duplicated by `natDexNum`. **UNVERIFIED:** the exact unique count.
- `SpeciesToNationalPokedexNum()` (`src/pokemon.c:4700`) returns `gSpeciesInfo[species].natDexNum`, which is why alternate forms collapse to one Pokédex record — reuse this for the tracker's Y.
- `GetSetPokedexFlag(natDexNo, FLAG_GET_SEEN/FLAG_GET_CAUGHT/FLAG_SET_SEEN/...)` writes `gSaveBlock1Ptr->dexSeen/dexCaught` (`src/pokedex.c:4487`).
- Seen flags are currently set at battle end from the *sent-out* mons: `HandleSetPokedexFlagFromMon(&party[partySlot], FLAG_SET_SEEN)` inside `while (gBattleMainFunc ...)` in `src/battle_main.c:~5272`.
- Items: `struct ItemInfo` (`include/item.h:63`) has `importance:2`, `pocket:5`; `GetItemImportance()` (`src/item.c:862`) is what stops key items being sold (`src/shop.c:660`), tossed (`src/item_menu.c:2137`), or deposited (`src/player_pc.c:1415`). `POCKET_KEY_ITEMS` is therefore already "safe" storage.
- Existing lore items relevant to legendaries: `ITEM_ADAMANT_ORB = 401`, `ITEM_LUSTROUS_ORB = 402`, `ITEM_GRISEOUS_ORB = 403` (`include/constants/items.h:501-503`). **No** Rainbow Wing / Silver Wing constant exists (search returned 0 matches) — those must be added.

### 3.8 Naming collision warning

`src/fame_checker.c` + `include/fame_checker.h` already implement the Fame Checker. Do **not** name the reputation system "Fame" in code (`gFame`, `FameSystem`, `fame.c`). Use `Renown` (`gRenown`, `src/renown.c`) and keep "Fame" only in player-facing text if desired.

### 3.9 Maps available for scenes

`data/maps/` already contains `AquaHideout_1F`, `AquaHideout_B1F`, `AquaHideout_B2F`, `MagmaHideout_1F … 4F`, and FRLG `RocketHideout_B1F…B4F`. A dedicated prison map is only justified for the "captured" scene; I recommend one small new map (a 10×8 cell) reused by every capture branch, rather than editing hideouts that are used by real story scripts.

Map scripts use `map_script MAP_SCRIPT_ON_TRANSITION / ON_FRAME_TABLE / ON_WARP_INTO_MAP_TABLE` (`data/maps/LittlerootTown/scripts.inc:1`), which is where per-map resume logic belongs.

---

## 4. Friendship System Design

### 4.1 Data model (verified constraints applied)

One byte per character. 0–100 fits in `u8` and the band lookup is a comparison chain, no table needed.

```c
// include/constants/story_characters.h  (new)
enum StoryCharacter {
    STORY_CHAR_RIVAL = 0,
    STORY_CHAR_PROFESSOR,
    // ... fixed list
    STORY_CHAR_COUNT
};

// new member appended to the save struct (see §12)
struct StorySystemsSave {
    u8 friendship[STORY_CHAR_COUNT];   // 0..100
    u16 renown;                        // 0..65535, floored at 0
    // ... encounter + record payloads, see §12
};
```

> Typo guard for the implementer: the line above is illustrative pseudocode, not buildable; write the real enum in the style of `include/constants/*.h`.

### 4.2 Where the value lives and why

- **Do not** use event variables for friendship: 29 spare vars exist, but each is 2 bytes and untyped, and they are visible to every script — a single typo in a script can corrupt a character's score.
- **Do not** use flags: 124 spare saved flags exist, but relationship bands need an ordinal value, not a boolean.
- Use a small dedicated struct in `SaveBlock3` (§12). This gives bounds checking in one C helper and survives save/load automatically.

### 4.3 API (single choke point)

```c
// src/story_systems.c (new)
u8   Friendship_Get(enum StoryCharacter c);
void Friendship_Set(enum StoryCharacter c, u8 value);      // clamps 0..100
void Friendship_Add(enum StoryCharacter c, s8 delta);      // clamps 0..100, no decay
u8   Friendship_GetBand(enum StoryCharacter c);            // 0..4
bool32 Friendship_IsAtLeast(enum StoryCharacter c, u8 v);
```

Script access via two specials, registered in `data/specials.inc`-style tables and `src/field_specials.c`:

- `special GetFriendshipBand` → result in `VAR_RESULT`.
- `special AddFriendship` → inputs `VAR_0x8004` (character) and `VAR_0x8005` (signed delta).

Existing precedent for this pattern: `GetSetPokedexFlag` script wrapper `ScrCmd_`-style functions in `src/scrcmd.c`, and the many `special` functions in `src/field_specials.c`.

### 4.4 Friendship bands

Keep them as data, not `if` chains, so tuning is one line:

```c
static const u8 sFriendshipBandMin[5] = { 0, 20, 40, 60, 80 };
```
`GetBand(v)` returns the highest index whose minimum is `<= v`. Values 80–100 → band 4. This matches the requested table exactly and stays configurable if you add a sixth band later.

### 4.5 Anti-farming

Every awarding path must be one-shot. The mechanism that already exists and is proven in this codebase is the **flag guard**:

```
@ data/scripts/...
call_if_unset FLAG_FR_EVENT_RIVAL_HELPED, EventScript_RivalHelped_Award
setflag FLAG_FR_EVENT_RIVAL_HELPED
```

Do **not** guard on `VAR` comparisons alone; a variable can be overwritten by a later event. Use `FLAG_UNUSED_0x8xx` values for these, defined with descriptive names in `include/constants/flags.h` (never reuse a `FLAG_UNUSED_*` name silently — rename the constant).

### 4.6 Decay

**Recommendation: no decay.** Justification is technical, not just design: there is no per-map, per-session tick hook that runs cheaply on every step, and adding one means touching `src/overworld.c` step callbacks or `src/time_events.c` daily events. A daily decay would also be lost if the player never saves, and would need its own "last decayed day" field (RTC-dependent). The system is small enough that decay adds a save field, a hook, and a class of bug for no mechanical gain.

### 4.7 UI options, evaluated

| Option | Effort | Verdict |
|---|---|---|
| Hidden, band revealed by one NPC | Low — one script, one `msgbox` chain | **Recommended.** Fits the "character-driven" tone and needs no art. |
| Show bands in the Trainer Card | Medium — `src/trainer_card.c` edits, needs new graphics | Possible later. |
| Dedicated relationship screen | High — new C menu, art, text | Not now. |
| Show raw number anywhere | — | Avoid; it invites optimisation and exposes a system you may want to retune. |

---

## 5. Renown System Design

### 5.1 Name

Code name: **Renown**. Player-facing text may say "Fame" if you prefer, but keep the identifier distinct from the Fame Checker (`src/fame_checker.c`).

### 5.2 Data and invariants

`u16 renown` in the new save struct. `Renown_Add(s16 delta)` clamps at 0 and at `RENOWN_MAX` (config, default 65535). Because it is unsigned in storage, the floor is enforced in one place — never at call sites.

```c
void Renown_Add(s16 delta) {
    s32 v = (s32)gStorySave.renown + delta;
    if (v < 0) v = 0;
    if (v > RENOWN_MAX) v = RENOWN_MAX;
    gStorySave.renown = v;
}
```

### 5.3 Reward table

Put it in one place so it is tunable and testable:

```c
// include/config/story_systems.h  (new)
#define RENOWN_GRUNT_SOLO        50
#define RENOWN_GRUNT_ASSISTED    20
#define RENOWN_GRUNT_CAPTURE    (-20)
// ... admin 100/40/-40, commander 150/60/-60, leader 250/100/-100
```

Or, cleaner for six ranks × three outcomes: a `static const s16 sRenownTable[EVIL_RANK_COUNT][3]` in `src/story_systems.c` initialised from those macros. Prefer the table: one loop-free lookup, and the test matrix can enumerate it.

### 5.4 Duplicate protection

The award function takes the **encounter ID**, not a raw amount:

```c
void Renown_AwardEncounter(u8 encounterId, u8 outcome); // outcome: SOLO/ASSISTED/CAPTURE
```

It returns early if the encounter's `rewardPaid` bit is set, then sets that bit atomically with the award. This makes rematches, reloads and re-entered scripts harmless even if a script erroneously calls it twice. This is the same pattern the Pokédex uses (`FLAG_SET_CAUGHT` is idempotent), and it avoids depending on trainer flags, which are only set on victory.

### 5.5 Future uses

Because renown is read through `Renown_Get()`, NPC dialogue conditions, shop criteria (`src/shop_criteria.c` already exists and supports criteria functions) and quest gates can all query it later without schema changes.

---

## 6. Evil Organization Encounter State Machine

### 6.1 Why the state must be split in two

There are two different kinds of state, and conflating them is the classic failure mode here:

1. **Story state** — where the player is in the scene, which is naturally expressed as an encounter state enum, best stored as bits and driven by scripts.
2. **Battle state** — the enemy team's HP/status/PP, which is *engine* data that `CreateNPCTrainerParty` destroys (`ZeroPartyMons`) on every attempt.

### 6.2 Encounter state enum

Use the requested set, plus one state the design implies but the request omits (`RIVAL_BATTLE_LOST`) so that "rival is waiting" is not conflated with "rival just arrived":

```
EVIL_ENC_NOT_STARTED        = 0
EVIL_ENC_SOLO_LOST          = 1   // loss registered, branch chosen, scene not yet played
EVIL_ENC_RIVAL_BATTLE_PENDING = 2 // rival scene finished, double battle ready to start
EVIL_ENC_RIVAL_BATTLE_LOST  = 3   // player blacked out / returned; rival waiting
EVIL_ENC_CAPTURE_PENDING    = 4   // bad-branch: capture scene queued
EVIL_ENC_CAPTURED           = 5   // inside the cell, rescue not yet played
EVIL_ENC_COMPLETED          = 6   // permanently done
EVIL_ENC_FAILED_LOCKED      = 7   // optional: unrecoverable/invalid state, logged
```

3 bits per encounter. 64 encounters = 192 bits = **24 bytes**. Plus one `rewardPaid` bit per encounter (8 bytes for 64) plus one `completed` bit (8 bytes). That is **40 bytes for 64 encounters**, which comfortably covers a full organisation plus independents.

### 6.3 Transitions

| From | Trigger | To | Side effects |
|---|---|---|---|
| NOT_STARTED | Script starts a designated battle | NOT_STARTED | If friendship ≥ cutoff: `SetEvilEncounterActive(id)` sets `B_FLAG_NO_WHITEOUT`. |
| NOT_STARTED | Player wins the solo battle | COMPLETED | `Renown_AwardEncounter(id, SOLO)`; trainer flag set by engine; rewards paid. |
| NOT_STARTED | Player loses, friendship ≥ cutoff | SOLO_LOST | No blackout (flag set); script resumes at the loss branch. |
| SOLO_LOST | Rival scene plays | RIVAL_BATTLE_PENDING | Rival healed party (`HealPlayerParty`), rival object placed. |
| RIVAL_BATTLE_PENDING | Partner battle starts | RIVAL_BATTLE_PENDING | Party snapshot of the enemy applied after generation. |
| RIVAL_BATTLE_PENDING | Player+rival win | COMPLETED | Snapshot cleared; `Renown_AwardEncounter(id, ASSISTED)`; HP snapshot discarded. |
| RIVAL_BATTLE_PENDING | Player+rival lose | RIVAL_BATTLE_LOST | **Snapshot saved**; normal blackout allowed (flag cleared before this battle if you want a real Pokémon Center trip). |
| RIVAL_BATTLE_LOST | Player returns to the map | RIVAL_BATTLE_PENDING | Map `ON_TRANSITION` script sees the state, places the rival, heals, re-invites. |
| NOT_STARTED | Player loses, friendship < cutoff | CAPTURE_PENDING | No blackout; script warps to the cell map. |
| CAPTURE_PENDING | Capture scene plays | CAPTURED | Player object locked; rival "wins off-screen" via dialogue. |
| CAPTURED | Rescue scene plays | COMPLETED | `Renown_AwardEncounter(id, CAPTURE)` (floored at 0), rival heals, warp to Center. |
| any | Player saves mid-scene | same | State is in save; `ON_TRANSITION`/`ON_FRAME` resumes. |

### 6.4 The key technical decision: no C blackout hook for the good branch

Because `CB2_EndTrainerBattle` already honours `B_FLAG_NO_WHITEOUT`, the good branch is pure script:

```
@ designated grunt
setvar VAR_TEMP_EVIL_ENCOUNTER, ENC_GRUNT_ROUTE110_1
goto_if_ge VAR_FRIENDSHIP_RIVAL, EVIL_CUTOFF, EvilEnc_Good_Setup
... bad branch ...

EvilEnc_Good_Setup:
callnative EvilEncounter_BeginGoodBranch   @ sets NO_WHITEOUT, records active id
release
end
```

Then the battle's defeat script (`trainerbattle_single ..., EvilEnc_Good_Loss`) is the rival scene:

```
EvilEnc_Good_Loss:
lock
applymovement LOCALID_RIVAL, Common_Movement_WalkInPlaceFasterUp
waitmovement 0
msgbox EvilEnc_Text_RivalArrives, MSGBOX_DEFAULT
special HealPlayerParty          @ verified: src/script_pokemon_util.c:39
setvar VAR_0x8004, PARTNER_RIVAL
goto EvilEnc_RivalDoubleBattle
```

> `trainerbattle_single`'s defeat script is the only place this runs, so it cannot fire on a win. `PARTNER_RIVAL` is whatever `TRAINER_PARTNER(...)` constant you add; pass it via `setmultitrainerbattle` before `multi_do_fixed`.

**Caveat to test:** `B_FLAG_NO_WHITEOUT` prevents the whiteout but *does not heal* (documented in `include/config/battle.h`), which is exactly why the script must call the heal special explicitly.

### 6.5 Enemy party persistence

`CreateNPCTrainerPartyFromTrainer` begins with `ZeroPartyMons(party)`, and `GenerateMonFromTrainerMon` re-creates every mon from the trainer template. However `GeneratePartySeed` is `Crc32B(trainer) ^ READ_OTID_FROM_SAVE` (`src/trainer_util.c:12`), so **the same trainer produces the same species/IVs/nature/moves on every attempt in the same save file**. That means we do not need to serialise whole Pokémon (600 B); we only need per-slot deltas:

```c
struct EvilEncPartySnapshot {
    u16 hp[PARTY_SIZE];        // 0 = fainted, full HP = untouched
    u32 status[PARTY_SIZE];    // STATUS1_* bitfield
    u8  pp[PARTY_SIZE][4];     // optional, for accuracy
};  // 6*2 + 6*4 + 6*4 = 60 bytes
```

Rules:
- Snapshot is taken **after** each rival-assisted battle ends and **before** the party is rebuilt (hook point: `CB2_EndTrainerBattle`, or the end of the scripted battle branch).
- Snapshot is applied **after** `CreateNPCTrainerParty` in `DoTrainerBattle` and after level scaling, by writing `MON_DATA_HP`, `MON_DATA_STATUS`, `MON_DATA_PP1..4`.
- A mon that never entered battle must keep full HP: do not write HP for slots that are `hp == 0` in the snapshot unless the stored slot was actually fainted. Store an explicit `seen`/`entered` bitmask per slot (6 bits) so "not yet battled" and "fainted" are distinguishable.
- Snapshot is 60+1 bytes and only for the **active** encounter, so it costs one entry, not one per encounter.

**Verified:** `MON_DATA_HP`, `MON_DATA_STATUS`, `MON_DATA_PP1` are all settable (the `SetMonData` switch in `src/pokemon.c:2527+` includes them). `MON_DATA_LEVEL` is settable too, but it only writes `mon->level`; you must call `CalculateMonStats` afterwards.

**UNVERIFIED:** whether NPC followers (`FNPC_ENABLE_NPC_FOLLOWERS`) interfere with partner battles in your configuration; test it, because `CB2_EndTrainerBattle` has follower-specific restore logic.

### 6.6 Encounter identity table

```c
struct EvilEncounterDef {
    u16 trainerId;     // trainer whose battle is this encounter
    u8  rank;          // GRUNT/ADMIN/COMMANDER/LEADER/BOSS
    u8  id;            // dense 0..EVIL_ENCOUNTER_COUNT
};
static const struct EvilEncounterDef sEvilEncounters[] = { ... };
```

- Keyed on `trainerId`, because `gTrainers[DIFFICULTY_COUNT][TRAINERS_COUNT]` means the struct pointer differs per difficulty (`GetTrainerStructFromId`, `include/data.h:281`).
- Lookup returns `NULL` for anything not designated → the system cannot fire on ordinary trainers, Gym Leaders, Elite Four, or rival battles. **This table is the single source of truth for "designated".**
- Several grunts on one map are separate rows, hence separate encounter IDs. If two designated grunts are fought in one double battle, define them as **one** encounter and document it; the request does not specify, and a single battle should award once.

### 6.7 Guarding against unrelated battles

The battle-end hook must check three things before doing anything:

1. An active encounter ID is set (script explicit), **and**
2. `TRAINER_BATTLE_PARAM.continueScript` / the trainer ID is in the table, **and**
3. the battle was actually a trainer battle (`IsTrainerBattle()`), not a wild/ghost/Safari battle.

Do not infer "evil org" from trainer *class* alone. `TRAINER_CLASS_AQUA_ADMIN`, `TRAINER_CLASS_AQUA_LEADER`, `TRAINER_CLASS_MAGMA_ADMIN`, `TRAINER_CLASS_MAGMA_LEADER` exist (`include/constants/trainers.h:418,420,456,460`), but using class as the trigger would silently capture unrelated Aqua/Magma story battles that you may not want in the system.

### 6.8 Save during an incomplete sequence

The save flag system writes the whole `SaveBlock1/3`; if the player saves while a state is CAPTURED or RIVAL_BATTLE_LOST, the encounter's `ON_TRANSITION` script must be able to rebuild the scene from state alone. Therefore **every scene must be idempotent**: it must place NPCs, set positions, heal and re-open the battle from scratch, without relying on temporary variables. Practically:

- Put resume logic in the encounter map's `MAP_SCRIPT_ON_TRANSITION` (`data/maps/<Map>/scripts.inc`, pattern verified in `data/maps/LittlerootTown/scripts.inc:2`).
- Never rely on `VAR_TEMP_*` for anything that matters; `ClearTempFieldEventData` wipes temporary state.

The player cannot save during a battle, so the only mid-scene save points are overworld scenes — which the above covers.

---

## 7. Rival Scene Architecture

### 7.1 Reuse, don't rebuild

The rival already exists as an object event with graphics set by gender (`Common_EventScript_SetupRivalGfxId`, used in `data/maps/LittlerootTown/scripts.inc:34`). Reuse:

- `applymovement` + `waitmovement` for arrival/exit (standard, no new code).
- `special HealPlayerParty` for the heal (`src/script_pokemon_util.c:39`).
- `setmultitrainerbattle` + `multi_do MULTI_BATTLE_2_VS_1` or `multi_do_fixed` for the joint battle (`asm/macros/battle_frontier/battle_tower.inc:100-160`).
- `fadescreen`, `warp`, `waitstate` for the capture transition.

### 7.2 Scene inventory and scripting shape

| # | Scene | Mechanism | New map? |
|---|---|---|---|
| 1 | Rival arrives after solo loss | movement + `msgbox` | No |
| 2 | Rival heals party | `special HealPlayerParty` | No |
| 3 | Rival joins double battle | `multi_do_fixed MULTI_BATTLE_2_VS_1` with partner ID | No |
| 4 | Rival waits after failed double battle | `ON_TRANSITION` on encounter map, object visibility by flag | No |
| 5 | Repeated assistance until win | loop of 3–4 driven by state | No |
| 6 | Rival wins independently | dialogue + `msgbox`, no real battle needed | No |
| 7 | Rescue from cell | movement + `warp` out | **Yes — one cell map** |
| 8 | Rival mocks the player | plain `msgbox` variants selected by `goto_if` on band | No |
| 9 | Boss good/bad branches | one script, `goto_if_ge` on friendship | No |

### 7.3 Dialogue variation

Three variants per scene keyed by band (`Hostile/Unfriendly`, `Neutral`, `Friendly/Best Friend`) is enough; do not write one per band value. Select with:

```
goto_if_lt VAR_FRIENDSHIP_BAND, 2, Scene_Mock
```

### 7.4 Partner ID and rival party

The partner's party comes from `gBattlePartners[DIFFICULTY_COUNT][PARTNER_COUNT]` (`include/data.h:221`) and `FillPartnerParty(gPartnerTrainerId)` (`src/battle_setup.c:374`). Define one partner entry (or a few, for scaling tiers) and select it by script. **Do not** attempt to build the rival's party from friendship at runtime; partner parties are table data.

### 7.5 Prison map

One 10×8 indoor map is enough, with: a locked player position (movement type `MOVEMENT_TYPE_FACE_DOWN` plus `lockall`), a rival object hidden by flag until the rescue, a warp tile back to the last Pokémon Center, and a `MAP_SCRIPT_ON_TRANSITION` that re-places objects by state. Reusing `AquaHideout_B1F` is possible but risky: you would be editing a map used by the real story, and the request explicitly wants a scene, not a text box.

---

## 8. Enemy Level Scaling Design

### 8.1 Where to apply it

Apply in `DoTrainerBattle` (`src/battle_setup.c:495`) immediately after `CreateNPCTrainerParty`, before `CreateBattleStartTask`, and only when the trainer ID is in `sEvilEncounters`. This covers solo battles, the partner double battle, and any future scripted evil-org battle, because all of them route through `DoTrainerBattle`.

Do **not** modify `gTrainers` (it is `const`, and per-difficulty). Do **not** edit `src/data/trainers.party` levels, because that changes the base for every player.

### 8.2 Algorithm

```
u8 EvilEnc_ScaleLevel(u8 rank, u8 highestPartyLevel, bool32 hasSixthBadge) {
    s16 lvl;
    if (!hasSixthBadge)
        lvl = highestPartyLevel + 2;
    else
        lvl = highestPartyLevel + (rank == EVIL_RANK_GRUNT ? -5 : -1);
    if (lvl < 1) lvl = 1;
    if (lvl > MAX_LEVEL) lvl = MAX_LEVEL;   // MAX_LEVEL = 100, include/pokemon.h:159
    return lvl;
}
```

- Highest party level: loop `gSaveBlock1Ptr->playerParty[0..playerPartyCount-1]`, read `MON_DATA_LEVEL`, take max. Includes fainted mons — that is the stated requirement and it is also simpler (`CalculatePlayerPartyCount` counts non-eggs but not health).
- Sixth badge: `FlagGet(FLAG_BADGE06_GET)` (`include/constants/flags.h:1359+` defines the badge flag block).
- Apply per mon: `SetMonData(mon, MON_DATA_LEVEL, &lvl)` then `CalculateMonStats(mon)` then restore HP to full for a first-time encounter.

### 8.3 Interaction with the HP snapshot

Order matters. On every attempt:

1. `CreateNPCTrainerParty` (fresh mons, full HP).
2. Scale levels (all mons, including fainted ones — their max HP changes).
3. Apply the saved snapshot (HP/status/PP + entered bitmask).

Because scaling changes `maxHP`, a stored absolute HP value can exceed the new max after a level change. Store HP **as a fraction** (or recompute: `hp = storedHp * newMaxHp / oldMaxHp`) — simplest correct approach: store `u8 hpPercent` (`0..100`, plus a separate `fainted` bit) and reconstruct. Flag this explicitly in the implementation task; integer division on GBA is fine, no floats.

### 8.4 Level-scaling risks

- A level-100 player before the 6th badge gives level 100 enemies due to the +2 clamp; that is the stated rule, but it makes the pre-badge formula degenerate. Worth a config sanity note.
- Scale must not touch non-designated trainers. The table lookup guarantees this; add an assertion in debug builds (`assertf`) that scaling is only called for ids present in the table.

---

## 9. Legendary/Mythical Classification and Encounter Architecture

### 9.1 Classification (no single flag exists — verified)

```c
bool32 IsLegendaryOrMythical(enum Species species) {
    const struct SpeciesInfo *info = &gSpeciesInfo[species];
    return info->isRestrictedLegendary || info->isSubLegendary || info->isMythical;
}
```

- Flags are at `include/pokemon.h:474-477`. Measured counts in this repo: **53** restricted, **57** sub-legendary, **38** mythical entries (148 flag instances). Because alternate forms also set these flags, the *species* total must be computed by de-duplicating `SpeciesToNationalPokedexNum(species)`.
- Ultra Beasts (`isUltraBeast`) and Paradox (`isParadox`) are deliberately **excluded** from this definition unless you want them in the tracker. The request says "Legendary or Mythical", so exclusion is the literal reading. **Decision needed if you want UBs included.**

### 9.2 Level 100 enforcement

There are exactly three creation paths to cover (all verified):

| Path | Function | File |
|---|---|---|
| Wild (grass/water/rocks/fishing) | `CreateWildMon` | `src/wild_encounter.c:499` |
| Scripted/static | `CreateScriptedWildMon` / `CreateScriptedDoubleWildMon` | `src/script_pokemon_util.c:124,142` |
| Any future path | — | add an `assertf` in a shared helper |

Recommendation: one helper `LegendaryMon_EnforceLevel(struct Pokemon *mon)` called at the end of both creation functions, which sets `MON_DATA_LEVEL = 100` and calls `CalculateMonStats`. Do **not** put this into `CreateMon` globally — that function is also used for eggs, daycare and gifts, and a species-flag check there would create surprising side effects (`CreateMon` is called from `GenerateMonFromTrainerMon` too).

Also add a debug assertion in `setwildbattle` handling (`ScrCmd_setwildbattle`, `src/scrcmd.c:2486`) so an authored script that writes level 70 for a legendary fails loudly in debug builds instead of shipping wrong.

### 9.3 Central capture prevention

**Use the existing gate** — this is the cleanest possible answer and requires no new mechanism:

1. `WE_FLAG_NO_CATCHING` (`include/config/wild_encounter.h:16`, currently `0`) is checked in `GetBallThrowableState()` (`src/item_use.c:1128`), which is consulted by `CannotUseItemsInBattle` before the ball is used → the player sees "POKé BALLS cannot be used right now!" and **no throw animation occurs**.
2. Set the flag for the duration of a legendary battle. The flag is cleared on map load (`src/overworld.c:458`), so it cannot leak.
3. Add the same check in `Cmd_handleballthrow` (`src/battle_script_commands.c:5901`) as a belt-and-braces guard, so a future custom ball, a battle-script `throwball`, or a debug command cannot bypass it.

Where to set it: in the same place as the level enforcement (`CreateWildMon` / `CreateScriptedWildMon`) plus at battle start. Prefer battle start (`DoStandardWildBattle` / `BattleSetup_StartScriptedWildBattle`) so the flag is definitely set before the first turn; also exclude legendaries from Safari encounters, because the Safari flow has its own ball counters (`src/safari_zone.c`).

**Gap to decide:** the flag is global for the battle. In a double wild battle where a legendary and a normal mon appear together, the normal mon also becomes uncatchable. Recommendation: never generate legendaries in double wild battles.

### 9.4 Rare wild encounters — do not use the normal tables

`struct WildPokemon` has no probability field; probability comes from slot weights in `ChooseWildMonIndex_Land()` and the area encounter rate (`EncounterOddsCheck`, `WildEncounterOdds` in `src/wild_encounter.c`). Putting a legendary in a slot gives it ~1/12 of a ~10–20% encounter rate — far too common.

Recommended design: an **independent legendary roll** in `StandardWildEncounter` (`src/wild_encounter.c`, declared in `include/wild_encounter.h`):

```
if (LegendaryEncounter_TryRoll())   // returns TRUE if it created the mon
    return TRUE;                    // skip the normal table this step
```

```c
struct LegendaryHabitat {
    u8  mapGroup, mapNum;
    u8  area;            // land / water / cave
    u16 species;
    u16 oneInN;          // e.g. 8192; per-species configurable
    u16 requiredFlag;    // 0 = no gate
    u16 requiredVar, requiredVarValue;
};
```

- Roll once per *encounter check*, not per step; the engine already throttles encounter checks.
- `oneInN` per species satisfies "different species can have different probabilities" and "configurable individually".
- The habitat table satisfies "not every legendary in every area".
- Gate fields satisfy "Groudon/Kyogre/Rayquaza must not appear before their event": give them entries with `requiredFlag = FLAG_SYS_GAME_CLEAR` (or the specific story flag) — or, simpler and safer, **do not add them to the habitat table at all** and implement them only through `setwildbattle` scripts. I recommend the latter: absence from the table is impossible to get wrong.
- Environment check for habitat sanity: `gMapHeader.mapType` and `MapGridGetMetatileBehaviorAt()` (pattern used by `BattleSetup_GetEnvironmentId`, `src/battle_setup.c:772+`).

**Cost:** the table is `const` in ROM; 30–40 entries × ~10 bytes ≈ 400 B ROM. No save cost. Runtime cost is one table scan on an encounter check — acceptable.

### 9.5 Static/script encounters

`setwildbattle species, level, item` → `CreateScriptedWildMon` is already enough. The level-100 helper + capture flag + record hook make them behave identically to wild encounters. This is the correct place for Groudon/Kyogre/Rayquaza story fights, and also for Mew/Giratina scripted events.

---

## 10. Legendary Discovery, Victory and Collection Rewards

### 10.1 Two records, two mechanisms

| Record | Storage | Why |
|---|---|---|
| Encountered | `dexSeen` bit (existing) **or** a new bitfield | `FLAG_SET_SEEN` already de-duplicates forms via `natDexNum`; costs 0 bytes. |
| Defeated | **new** bitfield indexed by `natDexNum` | There is no existing "defeated but not caught" concept. `dexCaught` cannot be used (legendaries are uncatchable by design). |

New bitfield size: `(NATIONAL_DEX_COUNT + 7) / 8`. **UNVERIFIED:** exact `NATIONAL_DEX_COUNT`; it is far smaller than `NUM_SPECIES` (1701) because forms share a number. Budget ≈ 128–160 bytes and measure before committing.

Using `dexSeen` for discovery has one honest caveat: it is also written by evolution and trade code (`src/evolution_scene.c:594`, `src/trade.c:3069`). Legendaries cannot normally evolve or be traded in, so this is acceptable — but if you add gift legendaries, they would be pre-marked as discovered. If that matters, use a dedicated encounter bitfield instead (≈213 bytes at 1 bit/species, or ≈160 B at natDex resolution).

### 10.2 Where the hooks go

| Event | Hook | Notes |
|---|---|---|
| First encounter | inside `CreateWildMon` and `CreateScriptedWildMon` | Fires before the battle, so losing still records discovery — exactly the requirement. |
| Defeat | `CB2_EndWildBattle` / `CB2_EndScriptedWildBattle` (`src/battle_setup.c:672, 700`) when `gBattleOutcome == B_OUTCOME_WON` | Read the species from `gParties[B_TRAINER_OPPONENT_A][0]` here, before the party is reset. |
| Full HP on new encounter | automatic | Both creation functions build a fresh mon; the rule holds as long as you do **not** add legendary persistence. |

`CreateWildMon` is the single wild choke point (verified: `TryGenerateWildMon` and `GenerateFishingWildMon` both call it). `CreateScriptedWildMon` covers static encounters. Together they cover every path the request lists.

### 10.3 Discovery reward (the collection item)

Rules and their implementation:

- Award **once per species**, on first encounter, win or lose. Implement inside the same `LegendaryRecord_OnEncounter()` used by the seen flag: check prior bit → if not set, set it, then `LegendaryRecord_AwardItem(species)`.
- Never infer discovery from inventory. The record bit and item ownership are independent; owning the item early must not suppress the record (the bit check is on the record, not the bag).
- Bag full: `CheckBagHasSpace(item, 1)` then `AddBagItem(item, 1)`; if it fails, either `AddPCItem` (`src/item.c`) or set a `pendingItem` per-species bit and retry at the next encounter. Do **not** silently drop it.
- Key Item protection is already provided by `GetItemImportance()` (`src/item.c:862`) — key items cannot be sold (`src/shop.c:660`), tossed (`src/item_menu.c:2137`), or moved to the PC (`src/player_pc.c:1415`). So put collection items in `POCKET_KEY_ITEMS` and set `importance`.
- **Capacity problem:** `BAG_KEYITEMS_COUNT` is 30 and there are ~100+ legendary species. See §13.

### 10.4 Victory reward (separate, configurable)

Do not couple victory to renown. Provide:

```c
struct LegendaryVictoryReward {
    u16 species;      // or NATDEX number
    u16 itemId;       // ITEM_NONE = nothing
    s16 renown;       // 0 = nothing
    u16 flagReward;   // 0 = none
};
```

with all entries initially `{ species, ITEM_NONE, 0, 0 }` except the ones you decide. Paid once via a `victoryPaid` bit (reuse the defeated bit as the guard: defeated is set exactly once). This satisfies "do not assume every species awards Fame" without committing to content now.

### 10.5 Duplicate protection across encounter methods

Because both creation paths funnel into the same record function, and the record function is guarded by a species bit, a species found in grass and later in a static event pays exactly once. No per-method bookkeeping is needed.

---

## 11. Tracker UI Design

### 11.1 What it must show

- Total designated species `Y` — **computed at runtime** by iterating `gSpeciesInfo[0..NUM_SPECIES]`, testing the three flags, and de-duplicating by `natDexNum`. Never hard-code 148 or 100; forms would inflate it.
- Encountered `X`, Defeated `A`.
- List of encountered species; undiscovered shown as `???` (or omitted — decision D9).

### 11.2 Options evaluated

| Approach | Work | Risk | Verdict |
|---|---|---|---|
| Extend the Pokédex (`src/pokedex.c`, 5,906 lines; `src/pokedex_plus_hgss.c`) | High | Very high — dense, mode-based UI with seen/caught semantics that do not match "defeated" | Not recommended |
| New C screen modelled on `src/fame_checker.c` | Medium | Medium — needs art and list scrolling | Phase 2 option |
| Script-driven `multichoice` list + generated text | Low | Low — but pagination is manual | **Recommended first** |
| NPC-only counter ("You have met X of Y") + full list deferred | Very low | None | Good interim step |

### 11.3 Recommended implementation

- C specials returning values in `VAR_RESULT` / `VAR_0x8004..`: `LegendaryRecord_GetTotal`, `_GetEncounteredCount`, `_GetDefeatedCount`, `_GetNthEncountered(index)`, `_GetNthUndiscovered(index)`.
- A script builds a `multichoice` of 10 entries per page, with paging via a var, and prints names with `bufferstring` from `gSpeciesInfo[species].speciesName`.
- Later, if you want art, port the list layout from `src/fame_checker.c`.

---

## 12. Save Data and Memory Budget

### 12.1 Proposed payload

| Field | Size | Notes |
|---|---:|---|
| `friendship[STORY_CHAR_COUNT]` (16) | 16 B | u8 each, 0–100 |
| `renown` | 2 B | u16, floored at 0 |
| encounter states (64 × 3 bits) | 24 B | 8 states fit in 3 bits |
| `rewardPaid` bits (64) | 8 B | duplicate-award guard |
| active encounter id + rank | 2 B | only one active at a time |
| enemy snapshot: `hpPercent[6]`, `enteredMask`, `status[6]`, `pp[6][4]` | 1 + 6 + 24 + 24 = 55 B | active encounter only |
| defeated legendary bits (natDex resolution) | ≈ 160 B | **UNVERIFIED** until `NATIONAL_DEX_COUNT` is confirmed |
| encountered ring buffer for the tracker list | 0 B | derived from the bitfield at runtime |
| **Total** | **≈ 267 B** | plus alignment |

No dynamic allocation, no floats; all fields are fixed-size and fit `SaveBlock3`'s 1,624 B budget **if** `SaveBlock3` is not already loaded with optional payloads. `struct SaveBlock3` is compile-time gated (`OW_USE_FAKE_RTC`, `FNPC_ENABLE_NPC_FOLLOWERS`, `USE_DEXNAV_SEARCH_LEVELS`, apricorns, Safari). Measure with the existing `CheckSaveBlock3Size` special (`src/debug.c:1889`) before wiring anything in.

### 12.2 Where it can go, in order of safety

1. **Existing filler arrays — save-compatible, zero layout change.** `struct SaveBlock1` has `u8 filler1[0x34]` at `0x988` (52 B) and `struct SaveBlock2` has `u8 filler_90[0x8]` (8 B). 60 bytes total. Enough for friendship + renown + encounter states + reward bits (52 B) with the snapshot and legendary bitfield left over.
2. **`SaveBlock3`** — up to 1,624 B minus what the enabled optional features use. This is the intended "spare" area and the natural home for the snapshot and bitfields.
3. **Reclaimed `SaveBlock1/2` space** via `include/config/save.h` — `FREE_MYSTERY_GIFT` 876 B, `FREE_MYSTERY_EVENT_BUFFERS` 1,104 B, `FREE_RECORD_MIXING_HALL_RECORDS` 1,032 B (SB2), etc. Use only features you genuinely do not ship.
4. **New sectors** — requires changing `NUM_SECTORS_PER_SLOT` / the sector table in `src/save.c`, which is the highest-risk change in the whole plan. Do not.

### 12.3 Compatibility verdict (honest)

- Option 1 is save-compatible: `filler1` is already reserved, so `sizeof(SaveBlock1)` does not change.
- Options 2 and 3 change `sizeof(SaveBlock1/2/3)`. The save system derives per-sector chunk sizes from `sizeof` (`SAVEBLOCK_CHUNK` entries in `src/save.c:60`), so an existing save file will be interpreted with shifted boundaries. There is **no version field** to migrate from.
- Consequence: the full feature set (snapshot + legendary bitfield) implies **a save-format break**. Plan it deliberately: wipe saves at the milestone, or write a one-time migration special that reads old sectors and rewrites new ones (significant work, and untestable without real old saves). **Unresolved decision D8.**

### 12.4 Values that should *not* be saved

- Rival/cell scene positions and NPC visibility: derive from state on `ON_TRANSITION`.
- Battle RNG state, opponent party object pointers.
- Any legendary HP: it must reset every encounter by design.

---

## 13. Technical Risks and Unresolved Questions

### 13.1 Risks, ranked

| # | Risk | Impact | Mitigation |
|---|---|---|---|
| R1 | Save-space exhaustion / layout break | Blocks shipping combined features | Decide placement first (§12); measure with debug specials before coding |
| R2 | `B_FLAG_NO_WHITEOUT` is a flag id of `0`; verify flag 0 is a normal saved flag and not aliased | If aliased, script sets/clears could clobber unrelated state | Verify `FlagGet(0)` behaviour and that no other constant equals 0; if in doubt expose a `special` instead of `setflag 0` |
| R3 | Key Items pocket is 30 slots, legendaries ~100+ | "One item each" impossible as inventory | Redesign (§13.2) |
| R4 | Partner battle availability | Only one partner id per battle; `gBattlePartners` tables are per difficulty | Verify `PARTNER_COUNT` and that the rival has a valid partner entry |
| R5 | HP snapshot + level scaling changes max HP | Restored HP can exceed/undershoot | Store percent + fainted bit, not absolute HP |
| R6 | Follower NPC (`FNPC_ENABLE_NPC_FOLLOWERS`) interacts with partner battles | Party swap save/restore could wipe the enemy snapshot | Test with followers on and off; snapshot after follower restore |
| R7 | Double wild battle with a legendary | Catchable normal mon becomes uncatchable; capture gate is battle-wide | Never spawn legendaries in doubles |
| R8 | `setwildbattle` authors arbitrary levels | Level-100 rule silently violated | Debug assert + central enforcement |
| R9 | Difficulty tables duplicate every trainer | Table keyed on trainer id only | Use `GetTrainerStructFromId` for data, id for lookup |
| R10 | Tracker count derived by iterating 1,701 entries | Slow if done every frame | Compute once at menu open; cache in a static |
| R11 | Renown/Friendship script drift | Multiple scripts awarding twice | Single C setter, idempotent by encounter id + flag guard |
| R12 | Legendary record uses `dexSeen`, which other systems also write | False "discovered" if legendaries ever gifted | Dedicated bitfield if gifts are planned |

### 13.2 The Key Item capacity problem (needs your decision)

Facts: `BAG_KEYITEMS_COUNT = 30` (`include/global.h:143`); each slot is a `struct ItemSlot` (4 B), so the `Bag` struct already reserves 120 B for key items inside the 15,696 B `SaveBlock1`. There are ~100+ legendary species after de-duplication.

Options:

| Option | Cost | Verdict |
|---|---|---|
| A. One key item per species | +70–100 slots × 4 B = 280–400 B in SB1, plus 100 item definitions in ROM, 100 icons | Requires freeing a `FREE_*` block; icon work is large |
| B. Lore items only (~20 species) + record bitfield for all | 0 extra save, ~20 icons | **Recommended**; matches "prefer existing lore-related items" |
| C. Items in PC storage (`pcItems`) | PC capacity is shared with normal items | Confusing for the player |
| D. No items, records only | 0 | Contradicts the request's item rule |

Recommendation: **B**, and treat "every species should have a collection item" as a long-term content goal, not a launch requirement. Note explicitly that `ITEM_RAINBOW_WING` / `ITEM_SILVER_WING` do not exist yet and must be added (existing lore items such as `ITEM_ADAMANT_ORB = 401` do exist).

### 13.3 Unresolved design decisions (I did not silently decide these)

- **D8** Save-format break: acceptable now, or must existing saves be preserved?
- **D9** Tracker: show undiscovered species as silhouettes/???, or hide them?
- **D10** Ultra Beasts / Paradox: in or out of the legendary set?
- **D11** Two designated grunts fought in one double battle: one encounter or two?
- **D12** Does capture ever destroy items/money, or only Renown?
- **D13** Should the bad-branch capture also be possible for Admins/Commanders/Leaders, or only grunts?
- **D14** Can the player re-fight a completed encounter via a rematch system? (Recommend: no; completion is permanent.)

---

## 14. Testing Matrix

### 14.1 Friendship and Renown

| Case | Setup | Expected |
|---|---|---|
| Below cutoff | friendship 59 | Capture branch |
| Exactly at cutoff | friendship 60 | Rival-help branch (either `>=` or `>` — pick one and test both sides) |
| Above cutoff | friendship 80 | Rival-help, best-friend dialogue |
| Minimum / maximum | set 0, add −10 / set 100, add +10 | Stays 0 / stays 100 |
| Renown at zero | renown 0, capture penalty | Stays 0, never wraps to 65535 |
| Renown near max | 65535, +250 | Clamped |
| Save/load | change values, save, reset, load | Values identical; bands identical |
| Duplicate award | call award special twice | Second call is a no-op |

### 14.2 Evil organisation encounters

| Case | Expected |
|---|---|
| Good, solo loss → assisted win | Rival scene plays; double battle; Renown ASSISTED once; encounter COMPLETED |
| Good, solo loss → assisted loss → return → retry | Rival waiting at location on return; party healed; enemy HP/status preserved |
| HP preservation detail | Fainted enemy stays fainted; 20 HP stays 20; untouched stays full |
| Save during RIVAL_BATTLE_LOST | On load, `ON_TRANSITION` restores rival and state; retry possible |
| Bad, capture | Real warp to cell map, mock dialogue, heal, warp to Center; encounter COMPLETED; Renown −20 floored |
| Same grunt twice | Second attempt impossible (state COMPLETED and/or trainer flag) |
| Two different grunts | Independent states; completing one does not complete the other |
| Grunt / Admin / Commander / Leader | Correct level formulas and Renown rows |
| Boss good / bad | Both end in joint victory; no negative Renown; LEADER reward once |
| Ordinary trainer loss | Normal whiteout; no system state touched |
| Gym Leader loss | Normal whiteout; no Renown change |
| Rival story battle loss | Normal behaviour; system not triggered |
| Trainer class Aqua but not designated | No capture, no Renown |

### 14.3 Legendary / Mythical

| Case | Expected |
|---|---|
| First wild encounter | Level 100; POKé BALLS disabled before throw; species recorded; item awarded once |
| First static encounter | Same, through `setwildbattle` |
| Same species via both methods | One discovery, one item |
| First encounter lost | Recorded as encountered; no defeat |
| First encounter won | Recorded defeated; victory reward per table |
| Repeat after loss | Full HP again; no new item |
| Repeat after victory | Full HP again; no duplicate reward |
| Alternate form | Same natDex number → one discovery, tracker total unchanged |
| Master Ball | Refused with "POKé BALLS cannot be used right now!", no animation |
| Custom ball (Strange/Premier/any future) | Refused through the same gate |
| Every encounter path | Level 100 (wild, static, future) |
| Habitat restriction | Legendary only appears in its listed maps |
| Groudon/Kyogre/Rayquaza | Never in grass before the event flag; only via script |
| Probability | Statistically verify 1/N (±1%) over 10,000 debug rolls |
| Tracker after save/load | X/Y and A/Y unchanged |

### 14.4 Tooling

- **Debug specials** already exist for size checks (`CheckSaveBlock1Size`, `CheckSaveBlock2Size`, `CheckSaveBlock3Size`) and for dex manipulation (`src/debug.c:2934+`). Add debug wrappers for friendship/renown/encounter state so scenes can be tested without replaying the story.
- **mGBA** is the realistic test target: save states for the HP-persistence cases, and a save-state taken *inside* a Pokémon Center to verify the return path.
- **Automated tests:** the repo has `test/` and a test runner (`src/test_runner_stub.c`, `include/test_runner.h`). Prioritise pure-logic tests (band lookup, Renown clamping, level formula, natDex de-duplication) over battle-UI tests. Battle-flow tests are possible but expensive; do not block on them.
- **Determinism check:** confirm the same trainer produces the same party across two attempts (CRC seed) before relying on HP deltas; log species/IVs on both attempts.

---

## 15. Phased Implementation Roadmap

Order is dependency-driven: save space and shared helpers first, so later phases do not get reworked.

### Phase 0 — Freeze the data contract
**Objective:** decide D8/D9/D10/D11 and the item strategy.
**Files:** none. **Complexity:** Low.
**Exit criteria:** written decisions; chosen save region; chosen legendary set definition.

### Phase 1 — Save foundation
**Objective:** one struct, one accessor, no gameplay.
**Files:** `include/global.h` (SaveBlock3 or filler), `src/save.c` (only if sizing changes), `src/story_systems.c` (new), `src/debug.c` (size/print specials).
**Tasks:** add struct + `STATIC_ASSERT` check; init on new game (`src/new_game.c`); debug print.
**Tests:** new game, save, load, verify bytes; `CheckSaveBlock*Size` still passes; `make -j$(nproc)` 0 errors.
**Risks:** layout shift. **Complexity:** Medium.
**Depends on:** Phase 0.

### Phase 2 — Friendship + Renown
**Files:** `src/story_systems.c`, `src/field_specials.c`, `include/config/story_systems.h` (new), `include/constants/story_characters.h` (new).
**Tests:** §14.1. **Complexity:** Low.
**Independent:** yes — ship and test alone.

### Phase 3 — Encounter table + level scaling
**Files:** `src/story_systems.c`, `src/battle_setup.c` (`DoTrainerBattle`).
**Tests:** formula table, badge gating, non-designated trainers untouched, difficulty variants.
**Complexity:** Medium. **Independent:** yes (no scenes yet).

### Phase 4 — Encounter state machine + good branch
**Files:** `src/story_systems.c`, `src/battle_setup.c`, encounter map scripts under `data/maps/<Map>/scripts.inc`.
**Tests:** §14.2 rows 1–4. **Complexity:** High.
**Depends on:** 2, 3.

### Phase 5 — Enemy HP/status snapshot
**Files:** `src/battle_setup.c`, `src/story_systems.c`.
**Tests:** fainted/partial/untouched; save/load; level change interaction.
**Complexity:** High (this is the riskiest C work). **Depends on:** 4.

### Phase 6 — Capture, cell map, rescue
**Files:** one new map (`data/maps/…`, `data/layouts/…`, `data/layouts/layouts.json`), scripts, `src/story_systems.c` (state transitions).
**Tests:** real warp both ways; mock dialogue; Renown floor; completion lock.
**Complexity:** Medium–High. **Depends on:** 2, 4.

### Phase 7 — Boss branches
**Files:** scripts only + partner entries in `src/data/trainers.party` / partner tables.
**Tests:** both branches end in victory; single reward.
**Complexity:** Medium. **Depends on:** 4, 6.

### Phase 8 — Legendary classifier + level 100 + capture gate
**Files:** `src/story_systems.c`, `src/wild_encounter.c`, `src/script_pokemon_util.c`, `src/item_use.c` (gate reuse), `src/battle_setup.c`.
**Tests:** §14.3 level/ball rows. **Complexity:** Medium. **Independent:** yes.

### Phase 9 — Records + discovery item
**Files:** `src/story_systems.c`, `src/battle_setup.c` (battle-end callbacks), item data `src/data/items.h` + `include/constants/items.h` (only the chosen items), icons.
**Tests:** once-only, bag-full fallback, form de-duplication with `SpeciesToNationalPokedexNum`.
**Complexity:** Medium. **Depends on:** 8.

### Phase 10 — Rare wild habitats
**Files:** `src/wild_encounter.c`, new `src/data/legendary_habitats.h` (new table), config header.
**Tests:** probability, habitat restriction, story gating, no legendary in doubles/Safari.
**Complexity:** Medium. **Depends on:** 8, 9.

### Phase 11 — Static/story encounters
**Files:** map scripts, `data/scripts/` include.
**Tests:** Groudon/Kyogre/Rayquaza unchanged before flags; scripted Mew/Giratina behave per rules.
**Complexity:** Low–Medium. **Depends on:** 8, 9.

### Phase 12 — Tracker UI
**Files:** `src/field_specials.c`, scripts, text; optional C screen.
**Tests:** totals after save/load; pagination; no undiscovered spoilers (per D9).
**Complexity:** Medium. **Depends on:** 9.

### Phase 13 — Integration, balancing, regression
**Files:** any.
**Tests:** full §14 matrix, fresh save playthrough, save/load at every state, `make -j$(nproc)`.
**Complexity:** High (time, not code).

---

## 16. Recommended First Implementation Phase

**Start with Phase 1 (save foundation) + Phase 2 (friendship/Renown), in a single branch, before touching any battle code.**

Why this order:

1. Save placement is the only decision that can force rework of everything else. Settling it first is cheap.
2. Friendship and Renown are pure data + one setter, testable with debug specials, and they produce the script-facing API (`getband`, `addfriend`, `renown`) that every later scene needs.
3. Phase 3 (scaling) can follow immediately and is independently testable without scenes.
4. The riskiest work (Phase 5, HP snapshot) is deliberately late, after the state machine and the scripts already work — so if it needs design changes, nothing above it is already built.

**Concrete first commit scope:** new save struct with `STATIC_ASSERT`, `Friendship_*` and `Renown_*` helpers, two debug specials, one test map or debug NPC that exercises them, and a clean `make -j$(nproc)`.

---

## Appendix — Feature Feasibility Table

| Feature | Existing support | New C code needed? | Event script work? | Save data needed? | Complexity |
|---|---|---|---|---|---|
| Friendship per character | None (vars/flags only) | Yes — struct + setters | Yes — award/gate calls | 16 B | Low |
| Friendship bands / cutoff | None | Yes — table + helper | Branching only | 0 | Low |
| Renown score + floor | None | Yes — clamp + setters | Award calls | 2 B | Low |
| Renown rank table + once-only | Trainer flags exist but victory-only | Yes — table + bit guard | None | 8 B | Low |
| Suppress blackout after a designated loss | `B_FLAG_NO_WHITEOUT` (verified) | No (special to set it is convenient) | Yes | 0 | Low |
| Rival arrives / heals | `HealPlayerParty`, movement, `applymovement` | No | Yes | 0 | Low |
| Player + rival vs one trainer | `BattleSetup_StartMultiBattle`, `multi_do` | No | Yes (partner id) | 0 | Medium |
| Enemy HP/status persistence | `gParties` + deterministic CRC party seed | **Yes** — snapshot save/apply | No | ≈ 55 B | High |
| Encounter identity + state machine | Flags/vars; no per-encounter states | Yes — bits + enum | Yes — transitions | 24 B | Medium |
| Capture scene + cell map | Warps, object events, maps | No | Yes + 1 new map | 0 | Medium |
| Rival mocks / dialogue variants | `msgbox`, `goto_if` on band | No | Yes | 0 | Low |
| Enemy level scaling | `SetMonData(MON_DATA_LEVEL)` + `CalculateMonStats` | Yes — formula + hook | No | 0 | Low |
| Legendary classification | `isRestrictedLegendary` / `isSubLegendary` / `isMythical` | Yes — helper + de-dup | No | 0 | Low |
| Level-100 enforcement | All three creation paths identified | Yes — helper in 2 files | Authoring discipline | 0 | Low |
| Uncatchable legendaries | `WE_FLAG_NO_CATCHING` gate (verified) | Yes — set flag + fallback check | `sets flag` or special | 0 | Low |
| Encountered record | `dexSeen` (existing) or new bits | Yes (hook at creation) | No | 0–213 B | Low |
| Defeated record | None | Yes — bitfield + hook | No | ≈ 160 B | Medium |
| Discovery item, once | `AddBagItem`, `GetItemImportance` | Yes — award + guard | No | 0 | Medium |
| Victory rewards (configurable) | None | Yes — table | No | 0 | Low |
| Rare wild encounters | `StandardWildEncounter` hook | Yes — habitat table + roll | No (data table) | 0 | Medium |
| Habitat restrictions | Map/metatile helpers | Yes — table | No | 0 | Low |
| Groudon/Kyogre/Rayquaza exception | Story flags, scripted battles | No | Yes (exclude from table) | 0 | Low |
| Tracker UI | `multichoice`, or `fame_checker.c` as model | Yes — counting specials | Yes — pages | 0 (derived) | Medium |
| Key item per species | Key pocket = 30 slots | — | — | **Blocked by capacity** | Very High |

### Legality note

Adding new item definitions, species-independent constants and config headers follows the repo's established patterns (`include/config/*`, `include/constants/*`, `src/data/items.h`). No external dependencies, no dynamic allocation, no floating point, and no new save sectors are proposed.

---

## Addendum — critical nuance about the two config flags

Both flags the plan relies on default to **`0`**, and flag `0` is `TEMP_FLAGS_START`:

- `include/constants/flags.h:14` — `TEMP_FLAGS_START 0x0`, commented *"These temporary flags are cleared every time a map is loaded."* There is no `FLAG_TEMP_0` symbol; index 0 is simply the first temporary flag.
- `include/config/battle.h:293` — `B_FLAG_NO_WHITEOUT 0`.
- `include/config/wild_encounter.h:16` — `WE_FLAG_NO_CATCHING 0`.

Implications:

1. **They are not saved** and are wiped on map load. That is good for this design (set just before a battle, cannot leak into the next map) and explains `FlagClear(B_FLAG_NO_WHITEOUT)` in `src/overworld.c:462`.
2. **They currently share the same flag id.** Because both are `0`, setting one sets the other. Harmless for a legendary battle (both behaviours wanted), but a hidden coupling for the evil-org good branch — remove it.
3. **Recommendation:** rename `FLAG_TEMP_5` and `FLAG_TEMP_6` (both marked `// Unused Flag`, `include/constants/flags.h:19-20`) to `FLAG_TEMP_NO_WHITEOUT` / `FLAG_TEMP_NO_CATCHING`, then point the two config defines at them. Do **not** use a saved flag: these must reset on map load.
4. **Whiteout resets battle flags and vars.** `include/config/battle.h` sets `B_RESET_FLAGS_VARS_AFTER_WHITEOUT TRUE`, and `Overworld_ResetBattleFlagsAndVars` clears battle flags/vars on whiteout. Never store encounter state, friendship or Renown in a battle flag/var — another reason for the dedicated save struct in §12.
5. Prefer a small `special` that sets the real flag constant over a bare `setflag 0` in generated scripts.
