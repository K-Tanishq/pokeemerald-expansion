# Project knowledge index

Catalogue of everything an agent or a person should read, and when. Read this before searching the repository.

**The source code is the final authority.** These files describe and explain. If a document and the code disagree, the code wins, and the document is a bug.

## The four knowledge roles

| Role | File | Rule |
| --- | --- | --- |
| Architecture | `docs/CODEBASE_MAP.md` | Verified facts about where things live. Update when a path or struct changes. |
| Design intent | `docs/EXPANSION_PLAN.md`, `rom-hack-systems-blueprint-friendship-renown-evil-org-encoun.md` | Gameplay decisions. Do not overwrite them by accident. |
| Current state | `TODO.md` | Feature status, open decisions D1–D15, verification backlog. This is the only place for status. |
| History | `docs/knowledge/LOG.md` | Append-only dated record of what changed. Never edit old entries. |
| Lessons | `docs/knowledge/PITFALLS.md` | Reusable traps: symptom → cause → rule. |
| Test evidence | `docs/MGBA_TEST_CHECKLIST.md` | What automation proves and what needs hand play. |

Do not put status in `LOG.md`. Do not put history in `TODO.md`. One fact, one home.

## Reading order by task

| Task | Read |
| --- | --- |
| Any task | `AGENTS.md` |
| Species, stats, moves, forms, sprites | `docs/CODEBASE_MAP.md` sections 1–6, `docs/tutorials/` |
| Map, warp, region work | `docs/CODEBASE_MAP.md` section 7 |
| Story systems (friendship, Renown, encounters) | `TODO.md` phases 1–5, blueprint §2 and §13 |
| Save data | `TODO.md` "Save-block size audit", `AGENTS.md` §4 |
| Battle flow or multi battles | `PITFALLS.md` battle entries, `docs/tutorials/how_to_dynamic_trainer_script.md` |
| Testing | `docs/MGBA_TEST_CHECKLIST.md`, `docs/tutorials/how_to_testing_system.md` |
| Cinematics / cutscenes | `docs/tutorials/cinematics.md`, `test/cinematics.c` |
| Resuming after a break | `TODO.md`, last two entries in `LOG.md` |

## Skills

Project skills live in `.agents/skills/` and load with `/name`. Desktop only; the web client does not read them.

| Skill | Use it when |
| --- | --- |
| `/plan-change` | The change touches more than one file, save data, scripts or battle flow. |
| `/debug-rom` | A check is red, a scene misbehaves, or a second fix is needed. |
| `/verify-rom` | Before saying a non-trivial change is done. |

## Setup note

Freebuff Desktop reads project instructions from the root `AGENTS.md` only, and the project-instruction setting is off until you turn it on. Nested `AGENTS.md` files are not read. `.clinerules` and `.cursor/` are not read.
