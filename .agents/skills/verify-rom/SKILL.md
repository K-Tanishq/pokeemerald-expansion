---
name: verify-rom
description: Prove a ROM hack change and write an honest handoff. Use at the end of any non-trivial change, before saying it works.
---

# Verify and hand off

Job: check the change against the request, not against your intention. Then report what you actually saw.

## 1. Build

```
wsl.exe -d FedoraLinux-45 -- bash -lc 'cd /home/KTanishq/Pokemon-Project/pokeemerald-expansion && make -j8'
```

- C, ASM or script change: the full ROM build is required. A test build alone is not enough.
- Read the exit status. Read every error line. Do not suppress a warning to get green.
- Markdown or doc-only change: no build needed. Say that.

## 2. Focused test

```
make check TESTS="<suite>"
```

- Read `/tmp/test.log` for `Tests PASSED/FAILED`. The command exits 0 even on failure.
- Run a test because the change touches logic, not to make a number go up.
- Fix a real failure at the cause. Never weaken an assertion or skip a test.

## 3. Review the diff, on two axes

**Standards** — does it follow `AGENTS.md`?
- No vanilla table names. No new config value where a config header already has one.
- No `malloc`, no float, no big stack arrays, no `printf`.
- LF endings. 4 spaces in C, tabs in `.s`/`.inc`.
- Every new `special` has a `def_special`. Save fields do not move existing data.
- Every changed line traces to the request. No unrelated cleanup.

**Request** — does it do what was asked?
- Check paths, names, constants, text and behaviour against the exact request.
- Check the negative case: what must still be blocked or unchanged.
- Check the repeat case: can the reward or state be applied twice?

## 4. State the evidence level

For each claim, say which one it is:

- **Proven by test** — the suite failed before the fix and passes after.
- **Proven by build** — compiles and links with 0 errors.
- **Not viewed** — a UI or gameplay change you did not see run. Say so and give the exact mGBA steps.
- **Not checked** — anything you could not run.

Never say "it works" from a build alone. Never say a screen "looks right" if you did not see it.

## 5. Update the knowledge

- `TODO.md`: change the status marker and the one-line state.
- `docs/knowledge/LOG.md`: append one dated entry — what changed, files, check result.
- `docs/knowledge/PITFALLS.md`: add an entry only if there is a reusable lesson.
- Do not copy the same fact into several files.

## 6. Handoff

Use this shape, short:

```
Changed:      files and what each one now does
Checked:      command + result, and which claim it proves
Not checked:  what needs hands-on play, with the steps
Risks:        save compatibility, unproven branches, follow-ups
```

End when the requested outcome is verified or the blocker is named. Do not add unrequested work.
