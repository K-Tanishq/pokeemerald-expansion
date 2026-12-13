# mGBA test checklist — story systems (Phases 1, 2, 3, 4, 4.5, 5, 5.1)

How to test every implemented phase in mGBA, and what is already proven without you.

Run `/verify-rom` before handing a gameplay change back, and quote the numbered step here
that proves it.

## 1. What is already proven

The automated suite runs on the mGBA test core, not on a hand-played ROM:

```
make check TESTS="Story systems"
```

23 tests pass (`test/story_systems.c`). They cover:

| Phase | Covered by the suite |
| --- | --- |
| 1 | Save-block sizes and offsets (52 B story block, `0x68` DNA block, snapshot at `0x24`), defaults, lazy migration. |
| 2 | Friendship default/clamp, every band threshold, one-shot guard flags, Renown floor/clamp, one-shot payout. |
| 3 | Encounter table rows 1 and 2, level formula before/after badge 6, level clamp, only designated opponents scaled. |
| 4 | 3-bit state round trip across byte boundaries, begin/re-entry block, rival-help gate, loss, complete-once, battle-loss matching, solo-loss retry → assisted Renown row, debug reset. |
| 4.5 | DNA block magic/version, index mapping, Deoxys forms, bitsets, counts, event-only legendaries, `DnaSamples_DebugValidate() == 0`. |
| 5 / 5.1 | Snapshot capture on loss only, entered mask, HP/status restore, fainted stays fainted with no status, unentered slots untouched, identity mismatch writes nothing, one pending snapshot, clear on win and on resolve. |

Bug found and fixed while writing the suite: `EvilEncounter_ScaleParty` set
`MON_DATA_LEVEL` and then called `CalculateMonStats`, which derives the level from
experience and wrote the old level back. Level scaling was a no-op in the party data.
It now sets the experience for the target level first.

Saving, loading, script flow and real battle behaviour still need you.

## 2. Setup

1. Build: `make -j8` in WSL. The ROM is `pokeemerald.gba`.
2. Open the ROM in mGBA.
3. Open the debug menu: **hold R and press START** in the overworld.
4. The story helpers are at **Utilities… → Story Systems…**:
   - `Rival friendship 60` — arms the rival-help path.
   - `Rival friendship 50` — disarms it (this is the default).
   - `Show story state` — prints friendship, Renown, both encounter states and the
     pending snapshot.

Encounter state numbers: `0` not started, `1` solo lost, `6` completed, `7` locked.
Badge 6 flag id for **Flags & Vars…**: `0x86C`.

Under **Utilities…** there is also **Story Assisted Battle**. It resets encounter 1, sets
rival friendship to 60, enters the encounter and starts the 2-vs-1 battle with the rival
as the AI partner. Use it to earn `EVIL_OUTCOME_ASSISTED` without walking to the woods.

## 3. Checks

### A. Save and load (Phases 1, 2, 4.5, 5)

1. Load a save (or start a new game and save once).
2. **Story Systems… → Show story state**. Write the numbers down.
3. **Rival friendship 60**.
4. Save in game, close mGBA, start it again, load the save.
5. **Show story state** again.

Pass: friendship is 60, and Renown, both encounter states and the snapshot number are
unchanged. No "save file is corrupted" or "internal battery" reset.

### B. Petalburg Woods, rival help (Phase 4)

1. **Story Systems… → Rival friendship 60**.
2. Walk into the Petalburg Woods scene (the Devon researcher event, from either side).
3. Before the battle, check the grunt's levels.
4. Lose on purpose.

Pass:
- The grunt's highest level is your highest party level + 2 (no badge 6 yet).
- No black-out. The rescue message plays and your party is healed.
- **Show story state**: encounter 1 is `1` (solo lost), and `VAR_STORY_ACTIVE_ENCOUNTER`
  is 0 (**Flags & Vars…**).

### C. Petalburg Woods, win (Phases 2 and 4)

1. Set friendship 60 again (or 50 — the win path does not need it).
2. Win the battle.
3. **Show story state**.

Pass: encounter 1 is `6` (completed) and Renown went up by 50. Re-entering the battle
is blocked, so Renown cannot be paid twice.

### D. Assisted battle with the rival partner (Phase 4)

This is the retry branch. The rival is the AI partner, so two Pokémon fight on your side.

1. **Story Systems… → Rival friendship 60**.
2. Walk into the Petalburg Woods scene as in check B, but this time lose on purpose.
3. After the rescue message, walk into the same trigger again.
4. The intro replays, then the rival says it will join you.
5. Win the 2-vs-1 battle.

Pass:
- The battle is a double battle: you and the rival against the grunt.
- The rival's name is RIVAL and its party is Taillow, Treecko and Ralts.
- After the win, **Show story state** shows encounter 1 as `6` and Renown went up by
  20 (the assisted row), not 50.
- If you lose the assisted battle, no black-out happens, the party is healed, the state
  stays `1`, and the trigger lets you try again.

Shortcut for the same battle without walking: **Utilities… → Story Assisted Battle**.

### E. Enemy snapshot (Phase 5 / 5.1)

1. **Rival friendship 60** (so a loss does not matter for the debug battle, but set it
   anyway to keep the save in a known state).
2. Save, then **Utilities… → Story Double Encounter**.
3. Damage enemy A, poison or burn it, let it damage enemy B, then lose.
4. Back in the overworld: **Show story state**. Snapshot should show encounter `2`.
5. Save, close mGBA, reopen, load. Snapshot must still be `2`.
6. Run **Story Double Encounter** again.

Pass: both opponents start with the HP and status they had when you lost. An opponent
that fainted stays fainted with no status. A party slot that never entered battle is at
full HP. Winning that retry clears the snapshot (state goes back to `none`).

### F. Level scaling across badge 6 (Phase 3)

1. Before badge 6, run the debug double encounter. Grunt levels = your highest + 2.
2. Set flag `0x86C` (**Flags & Vars…**), run it again. Grunt levels = your highest − 5.
3. Set your highest party member to a high level, for example with the **Party…** menu.
   The scaled level must stop at 100.

### G. Not testable by hand yet

- DNA sample tracking (Phase 4.5): no UI and no award path exists. Automated tests only.
- The `EVIL_ENC_RIVAL_BATTLE_PENDING/LOST` states and the capture branch: nothing writes
  those states yet. The assisted branch uses `EVIL_ENC_SOLO_LOST` as its retry gate.
- Old-save migration: the automated test covers the init path, not an actual old `.sav`.
  If you have one, load it and run **Show story state**; friendship must read 50.

### H. Cinematic prototype

Automated: `make check TESTS="Cinematics"` (3 tests) proves the gate flag, the hide flag
and the reset subroutine. It cannot prove graphics, movement or audio.

Hand play:

1. Build and open the ROM. Talk to the Researcher at Littleroot Town (17,15). A new game
   can reach it before the intro is over.
2. Pass: music fades out, the screen pulses, narration plays, an Infernape appears, walks
   down two tiles, its cry plays with a sparkle and camera shake, and the final line
   appears.
3. After the last fade, the player must move normally.
4. Talk again: the "resonance has faded" line only; no second reveal.
5. Save, close, reload: the Infernape stays hidden and the second line still plays.
6. **Utilities… → Story Systems… → Reset cinematic prototype**, then talk again: the full
   scene replays from the start.

Watch for: a frozen player after the scene, a leftover Infernape after reload, or the
music staying on `MUS_MT_PYRE_EXTERIOR` after the fade-in. Report the step that failed.

## 4. If something fails

Write down the phase, the step number, what you saw and **Show story state** output,
then send it back. Do not save after a failure if you want to retry from the same state.
