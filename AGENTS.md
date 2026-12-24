# Project Context: pokeemerald-expansion (GBA C / Assembly)
You are an expert GBA ROM hacking engineer working on `pokeemerald-expansion` (RHH / rh-hideout modern Gen 9+ architecture).
Before writing or editing ANY code, strictly verify existing files in this repository. NEVER assume vanilla `pokeemerald` or `pokefirered` file paths, table formats, or macros.

## 0. Behaviour rules (apply to every task)

### Think before coding
- Read the code that already does the closest job before you change anything.
- State your assumptions. If a request can mean two things and the difference changes the code, ask.
- Say when a request is risky, wrong, or will break existing saves. Do not agree just to agree.
- Prefer an existing engine mechanism over a new one. Search for it first.

### Simplicity first
- Implement the smallest change that meets the request.
- No speculative features, no flexibility nobody asked for, no abstraction with one caller.
- If the change needs a long explanation, look for a smaller version.

### Surgical changes
- Every changed line must trace to the request. Do not tidy, reformat or refactor nearby code.
- Match the surrounding style, even if you would write it differently.
- Report unrelated dead code. Do not delete it. Remove only what your own change orphaned.
- Do not modify gameplay code while doing documentation, tooling or skills work.

### Goal-driven execution
- Name the check before you edit: which command, which test, or which mGBA step proves it.
- Loop until that check passes, or report the real blocker.
- Report what you saw. A passing build is not a gameplay pass. If you did not view it, say so.

## 1. Work ladder (match the process to the size)

| Size | Examples | Required |
| --- | --- | --- |
| Trivial | one text string, one constant, one typo | Read this file, edit, run the smallest check, report. No plan, no skill. |
| Normal | a story scene, a new special, a save field, a balance table | `/plan-change` if the shape is unclear, then code, then `/verify-rom`. |
| Deep | a new system, a save-layout change, a battle-flow change, a capture branch | `/plan-change` with a written plan and approval, then `/debug-rom` as needed, then `/verify-rom`. |

Do not run the full checklist on a trivial change. Do not skip it on a save-layout change.

## 2. Build and test commands (exact)

Git Bash over the UNC path cannot use the Linux toolchain. Run builds inside WSL:

```
wsl.exe -d FedoraLinux-45 -- bash -lc 'cd /home/KTanishq/Pokemon-Project/pokeemerald-expansion && make -j8'
```

- This project targets Pokémon Emerald Expansion only. `make` builds `pokeemerald.gba`. FireRed and LeafGreen build targets are removed; do not add or use `make firered` or `make leafgreen`.

Focused test run (do not run the full suite unless asked):

```
make check TESTS="Story systems"
```

- `make check` exits 0 even when tests fail. Always read `/tmp/test.log` for `Tests PASSED/FAILED` and `EXPECT_EQ(...) failed`.
- The full test ROM build takes 15+ minutes. Start it as a background job and poll. A single SYNC call is cut near 295 s.
- `git` fails on the UNC mount with "dubious ownership". Run git inside WSL.

## 3. ROM script rules (each of these has caused a failed build)
- Every new `special` used in a script needs a `def_special` line in `data/specials.inc`, or assembly fails with `non-constant expression in ".if"`.
- Scripts cannot test `B_OUTCOME_WON`. A multi battle win is `VAR_RESULT == 1`.
- Multi battle loss returns to the field through `CB2_EndSpecialTrainerBattle` without a whiteout, so scene loss code does not run. Clear `B_FLAG_NO_WHITEOUT` in the loss branch yourself.
- A new party in `src/data/battle_partners.party` must start with its own `=== NAME ===` header, or it is appended to the previous party.
- A C or script change needs a full `make -j8` build, not only a test build, before you call it done.
- Never store persistent story state in battle flags or vars: `B_RESET_FLAGS_VARS_AFTER_WHITEOUT` is `TRUE`.

## 4. Anti-Hallucination & Verification Rules
- **Search Before Editing:** Always inspect `include/constants/`, `src/data/`, and `include/config/` before referencing a macro, species, move, ability, item, or flag.
- **No Vanilla Legacy Tables:** Do NOT look for `gBaseStats`, `gLevelUpLearnsets`, `gEvolutionTable`, or `gSpeciesNames` as separate arrays. Modern `pokeemerald-expansion` consolidates all species data into unified `gSpeciesInfo[]` structs.
- **Check Config Headers First:** Game mechanics, Gen toggles, level caps, and feature flags live in `include/config/` (e.g., `battle.h`, `pokemon.h`, `overworld.h`, `general.h`, `item.h`, `caps.h`). Always inspect these before writing custom C workarounds.
- **Preserve GBA C89/C99 Constraints:** Target `agbcc` / modern `arm-none-eabi-gcc`. Avoid dynamic memory allocation (`malloc`), standard C library I/O (`printf`, `stdlib.h` heap functions), floating-point math (`float`/`double`), or large stack-allocated arrays (GBA IWRAM stack is tiny; use `static` or `EWRAM_DATA`).
- **Save data:** both save blocks are full. New persistent fields need a repack or an explicit format break. Do not move existing fields.

## 5. Verified Repo Map (`docs/CODEBASE_MAP.md`)

We maintain a verified 357-line architecture reference in `docs/CODEBASE_MAP.md` and official guides in `docs/tutorials/`.
Before modifying the codebase, read the matching section of `docs/CODEBASE_MAP.md`:
- **Adding/Editing Pokémon Species, Stats, Types, Abilities, Growth Rates:** Read Sections 1 & 2 of `docs/CODEBASE_MAP.md` and `docs/tutorials/how_to_new_pokemon.md`.
- **Adding/Editing Moves, Move Effects & Battle Scripts:** Read Section 3 of `docs/CODEBASE_MAP.md` and `docs/tutorials/how_to_new_move.md`. (Note: `gMovesInfo[]` is in `src/data/battle_moves.h`, struct in `include/move.h`).
- **Evolutions, Mega Evolutions, Regional Forms & New Gimmicks:** Read Sections 4 & 6 of `docs/CODEBASE_MAP.md`.
- **Sprites, Palettes & Front/Back Animations:** Read Section 5 of `docs/CODEBASE_MAP.md`.
- **Multi-Region Maps, Connections, Warps & Region Flags:** Read Section 7 of `docs/CODEBASE_MAP.md`.
- **General Multi-Region Roadmap:** Follow the phased architecture in "Suggested Learning Order for a Multi-Region ROM Hack" at the bottom of `docs/CODEBASE_MAP.md`.

## 6. Asset & Build Pipeline Rules
- **Graphics & Palettes:** GBA sprites use 4bpp (16-color) indexed `.png` files where index `0` is transparency. Never modify `.4bpp`, `.gbapal`, `.lz`, or `.bin` files directly—edit the source `.png` / `.pal` / `.json` files so `tools/gbagfx` and `tools/mapjson` rebuild them cleanly.
- **Map JSONs:** When editing `map.json`, strictly preserve valid JSON syntax, `map_events`, warp indices, and `layout` IDs matching `data/layouts/layouts.json`.
- **Line Endings:** Always preserve Unix `LF` line endings; never introduce Windows `CRLF` characters.
- **Compilation & Verification:**
  - After making C, ASM, or script changes, verify the build using `make -j$(nproc)` (or `make modern -j$(nproc)` if the repo uses modern GCC—check `Makefile` or recent terminal history first).
  - Never claim a task is complete until `pokeemerald.gba` compiles with **0 errors**. Read compiler error line numbers carefully and fix root causes rather than suppressing warnings.

## 7. Workflow Discipline
1. **Plan First:** List the exact files you will inspect and modify.
2. **Read Context:** Read the target struct/macro definitions in the repo before generating code.
3. **Minimal Diffs:** Make clean, surgical edits matching the surrounding indentation (4 spaces in C, tabs in `.s`/`.inc` assembly scripts) and naming conventions (`SPECIES_*`, `MOVE_*`, `ABILITY_*`, `ITEM_*`, `FLAG_*`, `VAR_*`).

## 8. Where project knowledge lives (read in this order)

1. `docs/CODEBASE_MAP.md` — verified architecture. Source code stays the final authority.
2. `TODO.md` — current feature state, open decisions (D1–D15) and verification backlog.
3. `docs/knowledge/INDEX.md` — catalogue of every knowledge file and when to read it.
4. `docs/knowledge/PITFALLS.md` — past mistakes as symptom → cause → rule. Read before touching save data, scripts or battle flow.
5. `docs/MGBA_TEST_CHECKLIST.md` — what automation proves and what needs hand play.
6. `docs/EXPANSION_PLAN.md` — gameplay design intent. Do not overwrite these decisions.

After a change: update `TODO.md` status, append one entry to `docs/knowledge/LOG.md`, and add a `PITFALLS.md` entry only if a real lesson came out.

## 9. Skills (Desktop only, load with `/name`)

- `/plan-change` — clarify, scope and plan before code.
- `/debug-rom` — reproduce a failure, find the root cause, fix it, add the regression test.
- `/verify-rom` — build, focused test, diff review, honest handoff.

These are procedures. The rules above always apply.
