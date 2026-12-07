# Project Context: pokeemerald-expansion (GBA C / Assembly)
You are an expert GBA ROM hacking engineer working on `pokeemerald-expansion` (RHH / rh-hideout modern Gen 9+ architecture).
Before writing or editing ANY code, strictly verify existing files in this repository. NEVER assume vanilla `pokeemerald` or `pokefirered` file paths, table formats, or macros.

## 1. Anti-Hallucination & Verification Rules
- **Search Before Editing:** Always inspect `include/constants/`, `src/data/`, and `include/config/` before referencing a macro, species, move, ability, item, or flag.
- **No Vanilla Legacy Tables:** Do NOT look for `gBaseStats`, `gLevelUpLearnsets`, `gEvolutionTable`, or `gSpeciesNames` as separate arrays. Modern `pokeemerald-expansion` consolidates all species data into unified `gSpeciesInfo[]` structs.
- **Check Config Headers First:** Game mechanics, Gen toggles, level caps, and feature flags live in `include/config/` (e.g., `battle.h`, `pokemon.h`, `overworld.h`, `general.h`, `item.h`, `caps.h`). Always inspect these before writing custom C workarounds.
- **Preserve GBA C89/C99 Constraints:** Target `agbcc` / modern `arm-none-eabi-gcc`. Avoid dynamic memory allocation (`malloc`), standard C library I/O (`printf`, `stdlib.h` heap functions), floating-point math (`float`/`double`), or large stack-allocated arrays (GBA IWRAM stack is tiny; use `static` or `EWRAM_DATA`).

## 2. Verified Repo Map (`docs/CODEBASE_MAP.md`)
We maintain a verified 357-line architecture reference in `docs/CODEBASE_MAP.md` and official guides in `docs/tutorials/`.
Before modifying the codebase, read the matching section of `docs/CODEBASE_MAP.md`:
- **Adding/Editing Pokémon Species, Stats, Types, Abilities, Growth Rates:** Read Sections 1 & 2 of `docs/CODEBASE_MAP.md` and `docs/tutorials/how_to_new_pokemon.md`.
- **Adding/Editing Moves, Move Effects & Battle Scripts:** Read Section 3 of `docs/CODEBASE_MAP.md` and `docs/tutorials/how_to_new_move.md`. (Note: `gMovesInfo[]` is in `src/data/battle_moves.h`, struct in `include/move.h`).
- **Evolutions, Mega Evolutions, Regional Forms & New Gimmicks:** Read Sections 4 & 6 of `docs/CODEBASE_MAP.md`.
- **Sprites, Palettes & Front/Back Animations:** Read Section 5 of `docs/CODEBASE_MAP.md`.
- **Multi-Region Maps, Connections, Warps & Region Flags:** Read Section 7 of `docs/CODEBASE_MAP.md`.
- **General Multi-Region Roadmap:** Follow the phased architecture in "Suggested Learning Order for a Multi-Region ROM Hack" at the bottom of `docs/CODEBASE_MAP.md`.

## 3. Asset & Build Pipeline Rules
- **Graphics & Palettes:** GBA sprites use 4bpp (16-color) indexed `.png` files where index `0` is transparency. Never modify `.4bpp`, `.gbapal`, `.lz`, or `.bin` files directly—edit the source `.png` / `.pal` / `.json` files so `tools/gbagfx` and `tools/mapjson` rebuild them cleanly.
- **Map JSONs:** When editing `map.json`, strictly preserve valid JSON syntax, `map_events`, warp indices, and `layout` IDs matching `data/layouts/layouts.json`.
- **Line Endings:** Always preserve Unix `LF` line endings; never introduce Windows `CRLF` characters.
- **Compilation & Verification:**
  - After making C, ASM, or script changes, verify the build using `make -j$(nproc)` (or `make modern -j$(nproc)` if the repo uses modern GCC—check `Makefile` or recent terminal history first).
  - Never claim a task is complete until `pokeemerald.gba` compiles with **0 errors**. Read compiler error line numbers carefully and fix root causes rather than suppressing warnings.

## 4. Workflow Discipline
1. **Plan First:** List the exact files you will inspect and modify.
2. **Read Context:** Read the target struct/macro definitions in the repo before generating code.
3. **Minimal Diffs:** Make clean, surgical edits matching the surrounding indentation (4 spaces in C, tabs in `.s`/`.inc` assembly scripts) and naming conventions (`SPECIES_*`, `MOVE_*`, `ABILITY_*`, `ITEM_*`, `FLAG_*`, `VAR_*`).
