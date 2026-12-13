@ Shared cinematic script subroutines and common movements.

Cinematic_EventScript_FadePulseBlack::
	fadescreenswapbuffers FADE_TO_BLACK
	delay 20
	fadescreenswapbuffers FADE_FROM_BLACK
	return

Cinematic_EventScript_FlashAndShake::
	playse SE_ORB
	fadescreenswapbuffers FADE_TO_WHITE
	fadescreenswapbuffers FADE_FROM_WHITE
	setvar VAR_0x8004, 1
	setvar VAR_0x8005, 1
	setvar VAR_0x8006, 6
	setvar VAR_0x8007, 4
	special ShakeCamera
	waitstate
	waitse
	return

Cinematic_Movement_StepDown2::
	walk_down
	walk_down
	step_end

Cinematic_Movement_StepUp2::
	walk_up
	walk_up
	step_end
