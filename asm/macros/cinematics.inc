@ Reusable GBA overworld cinematic macros built on existing engine commands.

	@ Locks player and object events to start a cutscene.
	.macro cinematic_begin
	lockall
	.endm

	@ Restores map music (if requested), unlocks player/objects, and ends the script.
	.macro cinematic_end restore_bgm=TRUE
	.if \restore_bgm == TRUE
	fadedefaultbgm
	.endif
	releaseall
	end
	.endm

	@ Hardware-blended fade out/in safe for same-map cutscenes (preserves unfaded palettes).
	.macro cinematic_fade_out mode=FADE_TO_BLACK
	fadescreenswapbuffers \mode
	.endm

	.macro cinematic_fade_in mode=FADE_FROM_BLACK
	fadescreenswapbuffers \mode
	.endm

	@ Quick white flash using hardware lighten blend (no new tasks or palette buffers).
	.macro cinematic_flash_white
	fadescreenswapbuffers FADE_TO_WHITE
	fadescreenswapbuffers FADE_FROM_WHITE
	.endm

	@ Camera shake wrapper around special ShakeCamera.
	.macro cinematic_shake vpan=1, hpan=1, count=6, delay=4
	setvar VAR_0x8004, \vpan
	setvar VAR_0x8005, \hpan
	setvar VAR_0x8006, \count
	setvar VAR_0x8007, \delay
	special ShakeCamera
	waitstate
	.endm

	@ Respawns an actor cleanly at (x, y), preventing stale coordinates on re-entry.
	.macro cinematic_spawn_actor localId:req, hideFlag:req, x:req, y:req
	setflag \hideFlag
	removeobject \localId
	setobjectxyperm \localId, \x, \y
	clearflag \hideFlag
	addobject \localId
	.endm

	@ Removes a temporary cutscene actor and sets its persistent hide flag.
	.macro cinematic_despawn_actor localId:req, hideFlag:req
	removeobject \localId
	setflag \hideFlag
	.endm

	@ Moves an actor (or LOCALID_PLAYER) and waits for completion.
	.macro cinematic_move localId:req, movement:req
	applymovement \localId, \movement
	waitmovement 0
	.endm

	@ Plays a sparkle field effect at tile (x, y) and waits for cleanup.
	.macro cinematic_sparkle x:req, y:req, priority=0
	dofieldeffectsparkle \x, \y, \priority
	waitfieldeffect FLDEFF_SPARKLE
	.endm

	@ Plays a sparkle field effect at the live tile of an object event.
	.macro cinematic_sparkle_actor localId:req, priority=0
	getobjectcurrentxy \localId, CURRENT_POSITION, VAR_0x8004, VAR_0x8005
	dofieldeffectsparkle VAR_0x8004, VAR_0x8005, \priority
	waitfieldeffect FLDEFF_SPARKLE
	.endm

	@ Pans the camera using a movement script and cleans up the camera object.
	.macro cinematic_camera_pan movement:req
	special SpawnCameraObject
	applymovement LOCALID_CAMERA, \movement
	waitmovement 0
	special RemoveCameraObject
	.endm
