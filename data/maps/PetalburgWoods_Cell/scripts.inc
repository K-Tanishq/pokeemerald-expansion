PetalburgWoods_Cell_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, PetalburgWoods_Cell_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, PetalburgWoods_Cell_OnFrame
	.byte 0

@ The rival object uses OBJ_EVENT_GFX_VAR_0, so pick the sprite before the objects
@ are created. The sprite matches the player's gender, like the other rival scenes.
PetalburgWoods_Cell_OnTransition:
	call Common_EventScript_SetupRivalGfxId
	end

PetalburgWoods_Cell_OnFrame:
	map_script_2 VAR_TEMP_0, 0, PetalburgWoods_Cell_EventScript_Rescue
	.2byte 0

@ The player is warped in behind the bars. The guard taunts the player, the rival
@ walks in, beats the guard and mocks the player. The rival is not friendly: the
@ rescue is a favour the player owes, not kindness.
PetalburgWoods_Cell_EventScript_Rescue::
	lockall
	setvar VAR_TEMP_0, 1
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox PetalburgWoods_Cell_Text_GuardTaunt, MSGBOX_DEFAULT
	closemessage
	playbgm MUS_ENCOUNTER_AQUA, FALSE
	applymovement LOCALID_PETALBURG_WOODS_CELL_RIVAL, PetalburgWoods_Cell_Movement_RivalApproach
	waitmovement 0
	applymovement LOCALID_PETALBURG_WOODS_CELL_RIVAL, Common_Movement_WalkInPlaceFasterUp
	applymovement LOCALID_PETALBURG_WOODS_CELL_GRUNT, Common_Movement_WalkInPlaceFasterRight
	waitmovement 0
	msgbox PetalburgWoods_Cell_Text_RivalArrives, MSGBOX_DEFAULT
	msgbox PetalburgWoods_Cell_Text_GruntLoses, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_CELL_GRUNT, PetalburgWoods_Cell_Movement_GruntFlees
	waitmovement 0
	removeobject LOCALID_PETALBURG_WOODS_CELL_GRUNT
	msgbox PetalburgWoods_Cell_Text_RivalMocks, MSGBOX_DEFAULT
	closemessage
	giveitem ITEM_GREAT_BALL
	goto_if_eq VAR_RESULT, FALSE, PetalburgWoods_Cell_EventScript_BagFull
	msgbox PetalburgWoods_Cell_Text_RivalGift, MSGBOX_DEFAULT
	goto PetalburgWoods_Cell_EventScript_ToCenter

PetalburgWoods_Cell_EventScript_BagFull::
	msgbox PetalburgWoods_Cell_Text_BagFull, MSGBOX_DEFAULT

PetalburgWoods_Cell_EventScript_ToCenter::
	closemessage
	special HealPlayerParty
	msgbox PetalburgWoods_Cell_Text_ToCenter, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_PETALBURG_CITY_POKEMON_CENTER_1F, 7, 5
	waitstate
	releaseall
	end

PetalburgWoods_Cell_Movement_RivalApproach:
	walk_fast_left
	walk_fast_left
	walk_fast_left
	step_end

PetalburgWoods_Cell_Movement_GruntFlees:
	walk_fast_left
	step_end

PetalburgWoods_Cell_Text_GuardTaunt:
	.string "AQUA GRUNT: Sit tight, kid.\p"
	.string "The boss is going to want a word\n"
	.string "with you.$"

PetalburgWoods_Cell_Text_RivalArrives:
	.string "RIVAL: Get away from those bars.\p"
	.string "You let a grunt lock you in a cell.\n"
	.string "That is a new low, even for you.$"

PetalburgWoods_Cell_Text_GruntLoses:
	.string "AQUA GRUNT: No! Your POKéMON…\p"
	.string "I can't win this! I'm out of here!$"

PetalburgWoods_Cell_Text_RivalMocks:
	.string "RIVAL: I had to clean up your mess.\n"
	.string "Again.\p"
	.string "Don't think this means I care.\n"
	.string "I just can't have you lose to them.$"

PetalburgWoods_Cell_Text_RivalGift:
	.string "RIVAL: The DEVON researcher gave me\n"
	.string "this. Take it.\p"
	.string "He also said TEAM AQUA is after\n"
	.string "something in RUSTBORO.\p"
	.string "Do your own errands next time.$"

PetalburgWoods_Cell_Text_BagFull:
	.string "RIVAL: Your BAG is full.\n"
	.string "I'll keep this GREAT BALL, then.$"

PetalburgWoods_Cell_Text_ToCenter:
	.string "RIVAL: Your POKéMON are a wreck.\n"
	.string "I'll drop you at a POKéMON CENTER.\p"
	.string "Then you're on your own.\n"
	.string "Don't call me again.$"
