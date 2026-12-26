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

### I. Infernape Story 1 — Ancestral Rivalry

Automated: `make check TESTS="Infernape story"` proves starter-to-owner mapping, unmarked
and unknown-save blocking, Red/Leaf/Blue identity mapping, player-only Bag award, NPC
relic flag, badge 6 + new-system gate, completion persistence, player-Infernape slot
lookup, the Rillaboom duel flag helper, Chimchar debug setup, script persistence, the
single Rillaboom trainer party and that the three story partner IDs are gone. It cannot
prove map visuals, movement, camera framing, the actual battle runtime or the
cinematics.

Hand play in mGBA 0.10.5: hold **R** + **START** -> **Utilities...** -> **Story Systems...**.
Check these options are visible with these labels:
- **Infernape Story: Turtwig (Blue owns)**
- **Infernape Story: Chimchar (Player owns)**
- **Infernape Story: Piplup (Third trainer owns)**
- **Infernape Story: No 6th Badge**
- **Infernape Story: Reset**

Each setup warps to Route 121 at (20,7). The warden is at (20,4) facing down; the
signpost is at (21,4), read from (21,5). `FLAG_BADGE06_GET` is flag `0x86C` in
**Flags & Vars...**. Use **Player... -> Toggle gender** to test a male player (Red) or a
female player (Leaf); Blue is always the rival and the third trainer is Leaf for Red or
Red for Leaf. There is no `Legacy Hoenn save` option and the warden has no legacy path.

A. Entrance appearance, collision and restrictions

1. Run **Infernape Story: No 6th Badge**. Talk to the warden. Pass: he refuses; the
   forest does not open and the player can walk away freely.
2. Run **Infernape Story: Reset**. Pass: story flags/vars, warden-met flag, Rillaboom
   trainer flag and relic are clear; the warden gives the full warning again.
3. Run **Infernape Story: Turtwig (Blue owns)** (sets the 6th Badge). Inspect the gateway
   at row y=4, x=20. Pass: the fence left run ends with a right cap at (19,4); (20,4) is
   open ground where the warden stands in the gap; the signpost tile is at (21,4); the
   fence right run starts with a left cap at (22,4). The tree band behind the gap is
   intact at y=0..3. No broken tree tiles, no exposed berry-plot tiles, no missing fence
   caps and no seam appear. The open approach clearing is x=18..22, y=5..8.
4. Walk to the warden from the south (for example from (20,7) to (20,5)) and try to walk
   around him. Pass: (19,4), (21,4) and (22,4) are blocked by fence/sign, the tree band
   behind is blocked, and there are no invisible collision tiles or unintended walkable
   gaps. The warden does not obstruct the signpost.
5. Read the sign from (21,5) facing up. Pass: it identifies **ANCIENT FOREST** and can be
   read normally while the warden stands at (20,4).
6. First warden talk: pass: concise warning covers two territories (Infernape west,
   Rillaboom east), one reigning champion per lineage, titles passed through generations,
   repeated trespass by the Infernape champion, hostility spreading to baby Chimchar and
   Grookey, and the forest being dangerous; then a YES/NO prompt. Choose NO: pass: stay
   outside, no story starts, no warp.
7. Talk again. Pass: short reminder (not the full warning), then YES/NO. Choose YES. Pass:
   fade to Ancient Forest at (12,18), facing up, on the interior path with no actor on top
   of the player.
8. Walk down to (12,19) or (13,19). Pass: return to Route 121 at (20,5). Talk to the
   warden again: pass: short reminder and entry still works.
9. Forest map check: pass: outer tree walls, the 2x2 tree border, the central 2x2 tree
   divider with its gap, the west clearing (5,8), the east arena and the arrival path look
   clean, with consistent collisions and no invisible walls.

B. Opening gathering and camera framing

1. On first interior entry, Blue spawns at (12,17), the third trainer at (13,17), and the
   owner's Infernape bursts out at (12,16) without being called (Ball sound, flash, cry).
   Opening dialogue only names Birch's survey task and the warden's warning; it must not
   recite the detailed history.
2. Pass: before the burst the camera pans up two tiles. All four characters stay fully
   on screen: Blue, the third trainer and the player at the bottom, and the owner's
   Infernape. No character is cropped. The camera moves before the Infernape runs.
3. Pass: the owner's Infernape runs east (right 5) and up (up 3) to (17,13) without
   leaving the frame. Blue and the third trainer follow to (15,14) and (16,14); the player
   follows to (12,15). All remain visible during the follow movement and Blue's reaction.
   The camera then returns to the player before gameplay resumes.
4. Check all three setups and both players (Turtwig -> Blue's Infernape; Chimchar ->
   player's Infernape; Piplup -> Leaf's Infernape for a Red player, Red's Infernape for a
   Leaf player). Dialogue and relic handover must use the matching name, and positions and
   framing must stay the same.

C. Rillaboom confrontation, victory method and framing

1. Walk to the approach tile directly in front of the reigning Rillaboom. Rillaboom is at
   (18,10) facing down, so the only trigger tile is (18,11). Pass: the event starts only
   when the player steps onto (18,11); adjacent tiles such as (17,11) or (19,11) and all
   tiles on the old y=13 line do not start it. The player is placed on (18,11) facing up
   toward Rillaboom. The camera pans up two tiles before the actors spawn. Blue is at
   (15,12), the third trainer at (16,12), the trainer-owned Infernape at (17,11) and
   Rillaboom at (18,10). The player, Blue, the third trainer, the trainer-owned Infernape
   and Rillaboom are all fully visible, and no one is cropped during the dialogue.
2. Chimchar/player-owned run (**Infernape Story: Chimchar (Player owns)**): pass: a real
   single battle against Lv. 48 Rillaboom starts with **only the player's Infernape**
   active. Try the PKMN menu: switching is refused; other party members (Staraptor,
   Floatzel) never enter or replace Infernape. If Infernape faints, the battle is lost and
   the arena can be retried. If Infernape is fainted before the trigger, the "not able to
   fight" message appears instead of a battle. Test this with both Red and Leaf players
   and confirm the debug setup gives the player an Infernape for the duel.
3. Turtwig (Blue owns) and Piplup (third trainer owns, both Red and Leaf players): pass:
   **no battle begins**. A short overworld exchange plays with the actors still fully
   visible: the trainer-owned Infernape moves from (17,11) to (17,10), attacks with
   fire/double-slap sounds, flash and camera shake, Rillaboom recoils at (18,10), text
   says it sinks to one knee, and the owner's Infernape returns to (17,11), standing
   victorious with the correct trainer name.
4. Pass: both Infernape actors stay distinct. The trainer-owned Infernape is the attacker
   above; the reigning Infernape is still hidden until after the relic reveal.

D. Relic, reconciliation, ownership and persistence

1. After the victory, watch in this order and confirm everything stays on screen:
   Rillaboom falls at (18,10); the relic sparkle appears at (16,11); the relic is revealed;
   text says the relic was the source of the centuries-old hostility; only then the
   reigning Infernape spawns at (15,10) and walks to (17,10) while the trainer-owned
   Infernape remains visible at (17,11). Rillaboom rises at (18,10), the reigning Infernape
   and Rillaboom face each other, sparkle/flash/shake and cries play at (18,10), and the
   handshake text appears. No actor is cropped at any point.
2. Pass: the trainer-owned Infernape (17,11) and reigning champion (17,10) are both
   visible during the reconciliation; the reigning champion is not the attacker. Test this
   framing in all three owner setups and with Red and Leaf players.
3. Check the Bag: only the Chimchar run adds `ITEM_INFERNAPE_RELIC` to the Bag. Turtwig
   (Blue) and Piplup (third trainer) runs leave the Bag without it; the NPC keeps it via
   `FLAG_INFERNAPE_RELIC_KEPT_BY_NPC`.
4. Return to the warden after completion: pass: he acknowledges that the rivalry has ended
   and asks whether to visit again (YES enters, NO stays outside).
5. Save, close mGBA, reload inside or outside the forest: pass: completion persists; the
   story does not replay; re-entering shows the peaceful Rillaboom (18,10) and reigning
   Infernape (5,8), with no leftover Blue, third-trainer or owner-Infernape actors.

## 4. If something fails

## 4. If something fails

Write down the phase, the step number, what you saw and **Show story state** output,
then send it back. Do not save after a failure if you want to retry from the same state.
