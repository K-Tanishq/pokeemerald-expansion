---
name: plan-change
description: Turn a ROM hack request into a small agreed plan before code. Use when a change touches more than one file, save data, event scripts, battle flow or a new system.
---

# Plan a change

Job: understand the request, prove you read the system, and name the check that will prove the work. This skill makes no code edits.

## 1. Read before you ask

Read these, in this order:

1. `AGENTS.md` — the rules that always apply.
2. The matching section of `docs/CODEBASE_MAP.md`.
3. `TODO.md` — current state and open decisions D1–D15.
4. `docs/knowledge/PITFALLS.md` — known traps for the area you will touch.
5. The code that already does the closest job. Find it with `code_search`, not from memory.

If a request conflicts with a decision in `TODO.md` or `docs/EXPANSION_PLAN.md`, say so before planning around it.

## 2. Interrogate only real gaps

Ask at most three questions, and only when the answer changes the code. Good reasons to ask:

- Two readings of the request produce different player-visible behaviour.
- The change needs save space that does not exist.
- The change would break an existing save or an existing decision.
- A reward, threshold or state has no agreed value.

Do not ask about things you can read: file paths, existing macros, struct layout, build command.

## 3. Write the plan

Output this, short:

```
Request:        one sentence, in the user's words
Assumptions:    what I take as given, and why
Files:          create / modify / read-only
Approach:       the smallest change that works, in 3-5 steps
Rejected:       the bigger option I did not take, and why
Save impact:    none | new field (where, size) | format break
Check:          exact command or mGBA step that proves it
Not checked:    what this plan cannot prove
```

## 4. Complexity gate

Before you finish, test the plan:

- Is there an existing engine mechanism for this? Check `include/config/` and the codebase map first.
- Does every step trace to the request? Delete steps that only "prepare for later".
- Is any new abstraction used by one caller? Remove it.
- Is a new `special`, flag, var, save field or item needed? Each one is a cost: say so.
- Would a senior engineer say this is too much for the request? If yes, cut it.

## 5. Stop conditions

Stop and report instead of coding when:

- A save block has no free bytes for the plan.
- The plan needs a decision the user has not made.
- The request is already done in the codebase, or conflicts with a shipped decision.
- You cannot name a check that would prove the work.

## 6. Hand off

End with the plan and one line: `Approve, or tell me what to change.` Do not start editing in the same turn unless the user already approved the work.
