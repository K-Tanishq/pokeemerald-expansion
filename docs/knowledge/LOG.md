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
