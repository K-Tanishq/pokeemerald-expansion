---
name: debug-rom
description: Find and fix the root cause of a failing build, test or ROM behaviour. Use when a check goes red, a scene misbehaves, or the same fix has already failed once.
---

# Debug a ROM problem

Job: make the failure reproducible, find the first place it goes wrong, fix it there, and prove the fix with a test.

## 1. Reproduce first

- Get one command or one mGBA step that fails the same way every time.
- If you cannot reproduce it, say so. Do not fix from a guess.
- Record the exact error line or the exact in-game symptom before you change anything.

## 2. Read the real path

- Build error: open the file and line the compiler names. Read the macro definition it uses, not just the call site.
- Test failure: read `/tmp/test.log`. `make check` exits 0 even when tests fail. `EXPECT_EQ` prints arguments in call order.
- ROM symptom: trace the script (`data/maps/<map>/scripts.inc`, `data/scripts/`) and the C it calls. Check the `special` has a `def_special` line.
- Battle symptom: check whether the callback you expect actually runs. Multi battle loss returns through `CB2_EndSpecialTrainerBattle` without a whiteout.

## 3. Minimise

- Remove the parts that are not needed to fail. A smaller case points at the cause.
- Check the simple causes first: wrong constant, missing `def_special`, wrong include, wrong flag or var id, stale generated header.
- Check the premise. If two fixes that share one assumption both fail, test the assumption directly instead of writing a third fix.

## 4. Write the failing test

If the cause is logic in C and a local test path exists:

1. Add a test to `test/` (for story logic, `test/story_systems.c`) that fails for the reason you found.
2. Run `make check TESTS="<suite>"` and confirm it fails.
3. Fix the cause.
4. Run the same suite and confirm it passes. Do not widen the assertion to make it pass.

If no test path exists, say which manual mGBA step will prove the fix.

## 5. Fix the cause, not the symptom

- Fix at the first place the system went wrong.
- A guard is a fix only when the state it handles is legitimate.
- Do not add error handling for a case that cannot happen; remove the cause instead.
- Keep the diff surgical. No cleanup of unrelated code.

## 6. Check and record

- Run the smallest check that covers the change, plus a full `make -j8` build if C, ASM or a script changed.
- Report: symptom, cause, fix, check result, and anything still unverified.
- Add a `docs/knowledge/PITFALLS.md` entry when the cause was non-obvious or cost more than one attempt. One entry: symptom → cause → rule.
