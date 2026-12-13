# Overworld cinematics

A reusable way to stage story cutscenes with the existing GBA overworld engine. No video
files, no second playback engine, no new C subsystem. A cinematic is an ordinary event
script written with a small macro layer on top of the commands the engine already runs.

Files:

| File | Role |
| --- | --- |
| `asm/macros/cinematics.inc` | Composable scene macros. Include it before using them. |
| `data/scripts/cinematics.inc` | Shared script subroutines and movement lists (`call` these from any map). |
| `data/maps/LittlerootTown/scripts.inc` | Reference prototype: `LittlerootTown_EventScript_CinematicPrototype`. |
| `test/cinematics.c` | Regression tests for the gate flag and the reset path. |

The macro file is included globally in `data/event_scripts.s`, so every map script can
use it without adding an include.

## 1. Architecture

```
map event script
    cinematic_begin                 lockall
    msgbox / fade / bgm / movement  existing engine commands
    cinematic_spawn_actor           addobject at a fixed tile
    cinematic_move                  applymovement + waitmovement
    cinematic_flash / shake         hardware blend + ShakeCamera special
    cinematic_despawn_actor         removeobject + set hide flag
    cinematic_end                   restore map BGM, releaseall, end
```

Everything is script bytecode. The framework allocates **no EWRAM, no IWRAM, no save
data, no persistent task or sprite of its own**. Objects, field effects and the camera use
the engine's existing pools and are returned to those pools by the engine commands.

Why scripting and not C:

- The engine already has locking, movement, fades, field effects, cries, music and battle
  transitions. A C layer would duplicate them.
- Story state belongs in flags and vars (or the existing story save block), not in a new
  cutscene save area.
- Save compatibility: this change adds no fields, so old saves keep working.

## 2. Scene operations

### Scene and player control

| Macro | Expands to | Use |
| --- | --- | --- |
| `cinematic_begin` | `lockall` | Freeze the player and every object. Works from a talk script or a trigger. |
| `cinematic_end [restore_bgm=TRUE]` | `fadedefaultbgm` (optional), `releaseall`, `end` | Finish the scene and hand control back. The macro ends the script; do not add another `end`. |

Talk scripts should still `lock` + `faceplayer` before checking the completion flag, then
call `cinematic_begin`. Triggers can call `cinematic_begin` directly.

### Fades and visual effects

| Macro | Use |
| --- | --- |
| `cinematic_fade_out [mode]` | Hardware fade out without touching map palettes. Default `FADE_TO_BLACK`. |
| `cinematic_fade_in [mode]` | Reverse fade. Default `FADE_FROM_BLACK`. |
| `cinematic_flash_white` | One-frame white flash (`FADE_TO_WHITE` then `FADE_FROM_WHITE`). |
| `cinematic_shake [vpan] [hpan] [count] [delay]` | Camera shake via the existing `ShakeCamera` special. |
| `cinematic_sparkle x, y [priority]` | Sparkle field effect at a tile, waits for cleanup. |
| `cinematic_sparkle_actor localId [priority]` | Sparkle at an object's live tile. |
| `cinematic_camera_pan movement` | Spawn the camera object, run a movement list, remove it. |

`cinematic_fade_out`/`in` use `fadescreenswapbuffers`, which blends at the hardware level
and restores the previous blend on fade-in. Prefer them over `fadescreen` for same-map
scenes; use `fadescreen`/`warp` when the scene changes location.

For palette mood changes, prefer the existing weather system (`setweather`,
`doweather`/`resetweather`) or the area's own palette animation. Do not load extra
full-screen images.

### Actors: appear, move, disappear

| Macro | Use |
| --- | --- |
| `cinematic_spawn_actor localId, hideFlag, x, y` | Set the hide flag, `removeobject`, `setobjectxyperm`, clear the flag, `addobject`. Re-spawns cleanly at a fixed tile on every replay. |
| `cinematic_despawn_actor localId, hideFlag` | `removeobject` then set the hide flag. |
| `cinematic_move localId, movement` | `applymovement` + `waitmovement 0`. `LOCALID_PLAYER` is allowed. |

The hide flag must belong to the object in `map.json` and must also be set from the map's
`OnTransition` so a reload starts hidden. Spawn at a tile whose collision and elevation
are walkable; verify the map's `map.bin` block, not just the visual.

Temporary Pokémon are normal object events using
`OBJ_EVENT_GFX_SPECIES(SPECIES_NAME)`. No custom artwork is required.

### Dialogue and audio

Use the ordinary commands; no wrapper is needed:

- `msgbox text, MSGBOX_DEFAULT` + `closemessage`, `delay n` for beats.
- `playbgm MUS_x, FALSE` / `fadeoutbgm n` / `fadedefaultbgm`.
- `playse SE_x` + `waitse`, `playfanfare MUS_x` + `waitfanfare`.
- `playmoncry SPECIES_x, CRY_MODE_ENCOUNTER` + `waitmoncry`.

`cinematic_end` restores the map's default BGM. If a scene starts its own music, it must
call `cinematic_end` (or `fadedefaultbgm`) on every exit path.

### Gameplay integration

After the visual beat, use the normal commands in the same script:

- `trainerbattle_single` / `startbattle` for a scripted fight.
- `setwildbattle` + `dowildbattle` for a special encounter (never in a double battle).
- `giveitem`, `setflag`, `setvar` for rewards and progression.
- `warp` for a location transition.

Do not store story state in battle flags or vars: `B_RESET_FLAGS_VARS_AFTER_WHITEOUT` is
`TRUE`.

## 3. Create a new cinematic

1. **Pick the stage.** Reuse a map and its tileset. Verify candidate tiles are walkable by
   reading the layout's `map.bin` block data (`collision` bits 10–11, elevation bits 12–15).
2. **Add the actors to `map.json`.**
   - Permanent NPC: normal object event with a `local_id`.
   - One-shot reveal: object event whose `flag` is a dedicated hide flag.
   - Then add `setflag <hideFlag>` to the map's `OnTransition` (or the object appears on
     every load).
3. **Define movement lists** in `data/scripts/cinematics.inc` (shared) or the map's
   `scripts.inc` (local). End every list with `step_end`.
4. **Write the scene** in the map's `scripts.inc`:

```
MyMap_EventScript_RelicScene::
	lock
	faceplayer
	goto_if_set FLAG_MY_SCENE_DONE, MyMap_EventScript_RelicSceneDone
	cinematic_begin
	msgbox MyMap_Text_RelicIntro, MSGBOX_DEFAULT
	closemessage
	fadeoutbgm 1
	cinematic_fade_out
	playbgm MUS_MT_PYRE_EXTERIOR, FALSE
	cinematic_spawn_actor LOCALID_MY_MON, FLAG_HIDE_MY_MON, 18, 11
	cinematic_move LOCALID_MY_MON, Cinematic_Movement_StepDown2
	applymovement LOCALID_PLAYER, Common_Movement_FaceUp
	waitmovement 0
	playmoncry SPECIES_INFERNAPE, CRY_MODE_ENCOUNTER
	waitmoncry
	cinematic_sparkle_actor LOCALID_MY_MON
	call Cinematic_EventScript_FlashAndShake
	msgbox MyMap_Text_RelicReveal, MSGBOX_DEFAULT
	closemessage
	cinematic_fade_out
	cinematic_despawn_actor LOCALID_MY_MON, FLAG_HIDE_MY_MON
	setflag FLAG_MY_SCENE_DONE
	cinematic_fade_in
	cinematic_end

MyMap_EventScript_RelicSceneDone::
	msgbox MyMap_Text_RelicAlreadySeen, MSGBOX_DEFAULT
	release
	end
```

5. **Add the text** in the same file. Use `\n` for a new line, `\l` for a scrolling line,
   `\p` for a new page, `$` to end the string.
6. **Wire the trigger** in `map.json` (object `script`, coord event, or map script table).
7. **Add a debug reset** under `Utilities → Story Systems` so the scene can be replayed on
   a used save (clear the completion flag, set the actor hide flags, reset any vars).
8. **Build and test** (section 6).

## 4. Progression flags

- One **completion flag per scene**, e.g. `FLAG_CINEMATIC_PROTOTYPE_DONE`.
- Check it with `goto_if_set` at the top and show a short "already seen" line.
- Set it **after** the last gameplay reward and **before** the final fade-in, so an
  interrupted scene is replayed rather than skipped.
- One **hide flag per temporary actor**, set in `OnTransition` and re-set by the spawn and
  despawn macros.
- For multi-step scenes, store the step in a dedicated `VAR_*` and branch on it. Clear the
  var when the scene completes.
- Flags and vars live in the save block. Do not use a battle flag or battle var.

The prototype reuses two otherwise-unused slots: `FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON`
(0x20) and `FLAG_CINEMATIC_PROTOTYPE_DONE` (`SYSTEM_FLAGS + 0x83`). Both were
`FLAG_UNUSED_*`; no existing flag was disturbed.

## 5. Cleanup and interruption

- **Normal exit:** `cinematic_end` does `releaseall`, which unfreezes objects and closes
  any message box.
- **Actors:** `cinematic_despawn_actor` removes the object and sets its hide flag. If the
  scene ends early, the next map load's `OnTransition` removes it anyway.
- **Field effects:** every effect macro waits for its effect (`waitfieldeffect`,
  `waitstate`) before returning, so no orphan effect script is left running.
- **Camera:** `cinematic_camera_pan` always calls `RemoveCameraObject` after the movement.
- **Music:** restore it before `releaseall`. If a scene can exit through several branches,
  put `fadedefaultbgm` in a shared cleanup label and `goto`/`call` it.
- **Interruption:** the player cannot open the menu while `lockall` is active, so the scene
  cannot be saved halfway through. If the game is reset mid-scene, the completion flag is
  unset and the next visit replays the scene from the start.
- **Softlock rule:** never `end` a scene without `releaseall` (or `release` for a talk
  script). `cinematic_end` exists to make that hard to forget.

## 6. Test a cinematic

Automated (runs on the mGBA test core, no hand play):

```
make check TESTS="Cinematics"
```

The suite checks that the completion and hide flags are independent, that the gate runs a
scene once, and that the shared reset subroutine re-arms it. It cannot prove graphics,
movement or music.

Hand play in mGBA:

1. Build `make -j8` and open `pokeemerald.gba`.
2. Talk to the prototype researcher at Littleroot Town (17,15). A new game can reach it.
3. Watch the fades, narration, Infernape reveal, cry, sparkle and shake.
4. Confirm the player can move after the final fade.
5. Talk again: the "already seen" line must play, with no second reveal.
6. Save, close, reload: the completed state must persist and the Infernape must stay gone.
7. Debug menu (hold **R** + **START**) → **Utilities… → Story Systems… → Reset cinematic
   prototype**, then talk again to replay from the start.

Test with `FNPC_ENABLE_NPC_FOLLOWERS` both on and off if the map can have a follower: a
follower is released by `releaseall` and must not be left frozen.

## 7. Known limits

- **No skip button.** Dialogue advances with A/B, but there is no script command that
  polls input to abort a multi-step scene. Keep scenes short (under ~30 s) and split long
  story beats into separate scenes with their own completion flags.
- **One music track at a time.** Transitions are fade-out/fade-in, not a crossfade of two
  simultaneous tracks.
- **No per-scene palette grading.** Use weather or the map's palette animation; do not add
  full-screen images.
- **Object pool is finite.** The engine has a fixed object-event/sprite pool; a scene that
  spawns many actors can exhaust it. Reuse the map's existing NPCs and spawn at most a few
  temporary Pokémon.
- **No save-block fields were added.** Scene progress must fit in flags/vars, or in the
  existing `StorySystemsSave` if a future scene genuinely needs more state (that is a
  repack and a format break).
- **ROM cost:** tiny. The prototype moved ROM from ~80.72% to ~80.77%; EWRAM stayed at
  86.59% and IWRAM at ~85.5%. No new buffers, tasks or sprites are allocated by the
  framework; objects use the engine pool only while they are spawned.
