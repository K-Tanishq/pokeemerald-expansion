AncientForest_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, AncientForest_OnTransition
	map_script MAP_SCRIPT_ON_FRAME_TABLE, AncientForest_OnFrame
	.byte 0

AncientForest_OnTransition:
	call Common_EventScript_SetupRivalGfxId
	call Common_EventScript_SetupThirdTrainerCameo
	setflag FLAG_HIDE_ANCIENT_FOREST_BLUE
	setflag FLAG_HIDE_ANCIENT_FOREST_THIRD
	setflag FLAG_HIDE_ANCIENT_FOREST_OWNER_MON
	goto_if_set FLAG_INFERNAPE_STORY_DONE, AncientForest_OnTransitionDone
	setflag FLAG_HIDE_ANCIENT_FOREST_RILLABOOM
	setflag FLAG_HIDE_ANCIENT_FOREST_INFERNAPE
	end

AncientForest_OnTransitionDone:
	clearflag FLAG_HIDE_ANCIENT_FOREST_RILLABOOM
	clearflag FLAG_HIDE_ANCIENT_FOREST_INFERNAPE
	end

AncientForest_OnFrame:
	map_script_2 VAR_TEMP_0, 0, AncientForest_EventScript_CheckAccess
	.2byte 0

@ Badge 6 gate and first-entry story opening.
AncientForest_EventScript_CheckAccess::
	setvar VAR_TEMP_0, 1
	goto_if_set FLAG_INFERNAPE_STORY_DONE, AncientForest_EventScript_CheckAccessDone
	goto_if_unset FLAG_SYSTEM_NEW_SINNOH, AncientForest_EventScript_Sealed
	goto_if_unset FLAG_BADGE06_GET, AncientForest_EventScript_Sealed
	goto_if_eq VAR_INFERNAPE_STORY_STATE, 0, AncientForest_EventScript_Opening
AncientForest_EventScript_CheckAccessDone:
	end

AncientForest_EventScript_Sealed::
	lockall
	msgbox AncientForest_Text_Sealed, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_ROUTE121, 20, 7
	waitstate
	releaseall
	end

AncientForest_EventScript_Exit::
	lockall
	fadescreen FADE_TO_BLACK
	warp MAP_ROUTE121, 20, 7
	waitstate
	releaseall
	end

@ Phase B-D: Birch task, the two territories and their inherited champions,
@ then the owner's Infernape bursting out and running to Rillaboom territory.
AncientForest_EventScript_Opening::
	lockall
	call Common_EventScript_SetupRivalGfxId
	call Common_EventScript_SetupThirdTrainerCameo
	special InfernapeStory_GetOwnerSpecial
	copyvar VAR_0x8004, VAR_RESULT
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_NONE, AncientForest_EventScript_OpeningAbort
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_BLUE, FLAG_HIDE_ANCIENT_FOREST_BLUE, 11, 17
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_THIRD, FLAG_HIDE_ANCIENT_FOREST_THIRD, 12, 17
	msgbox AncientForest_Text_BirchTask, MSGBOX_DEFAULT
	closemessage
	call AncientForest_EventScript_SayThirdLine
	msgbox AncientForest_Text_TwoTerritories, MSGBOX_DEFAULT
	closemessage
	msgbox AncientForest_Text_InheritedRivalry, MSGBOX_DEFAULT
	closemessage
	msgbox AncientForest_Text_BabyHostility, MSGBOX_DEFAULT
	closemessage
	playse SE_BALL_OPEN
	waitse
	cinematic_flash_white
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_OWNER_MON, FLAG_HIDE_ANCIENT_FOREST_OWNER_MON, 11, 16
	playmoncry SPECIES_INFERNAPE, CRY_MODE_ENCOUNTER
	waitmoncry
	call AncientForest_EventScript_SayOwnerBurstOut
	applymovement LOCALID_ANCIENT_FOREST_OWNER_MON, AncientForest_Movement_OwnerInfernapeRuns
	waitmovement 0
	msgbox AncientForest_Text_BlueReacts, MSGBOX_DEFAULT
	closemessage
	call AncientForest_EventScript_SayThirdReacts
	msgbox AncientForest_Text_AllFollow, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ANCIENT_FOREST_BLUE, AncientForest_Movement_BlueFollow
	applymovement LOCALID_ANCIENT_FOREST_THIRD, AncientForest_Movement_ThirdFollow
	applymovement LOCALID_PLAYER, AncientForest_Movement_PlayerFollow
	waitmovement 0
	playse SE_PIN
	applymovement LOCALID_ANCIENT_FOREST_BLUE, Common_Movement_ExclamationMark
	waitmovement 0
	cinematic_fade_out
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_BLUE, FLAG_HIDE_ANCIENT_FOREST_BLUE
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_THIRD, FLAG_HIDE_ANCIENT_FOREST_THIRD
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_OWNER_MON, FLAG_HIDE_ANCIENT_FOREST_OWNER_MON
	setvar VAR_INFERNAPE_STORY_STATE, 1
	cinematic_fade_in
	cinematic_end

AncientForest_EventScript_OpeningAbort::
	releaseall
	end

@ Phase E: Rillaboom confrontation and the real battle.
@ The owner of the Chimchar line fights: Green alone, or Blue/Leaf/Red as
@ the AI partner in a 2-vs-1 battle, because the engine cannot give an NPC
@ control of the player's side.
AncientForest_EventScript_RillaboomConfrontation::
	lockall
	special InfernapeStory_GetOwnerSpecial
	copyvar VAR_0x8004, VAR_RESULT
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_NONE, AncientForest_EventScript_OpeningAbort
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_PLAYER, AncientForest_EventScript_CheckRelicSpace
	goto AncientForest_EventScript_ConfrontationSpawn
AncientForest_EventScript_CheckRelicSpace:
	setvar VAR_0x8005, TRAINER_RILLABOOM
	checktrainerflag VAR_0x8005
	goto_if TRUE, AncientForest_EventScript_CheckRelicSpaceFlag
	checkitemspace ITEM_INFERNAPE_RELIC
	goto_if_eq VAR_RESULT, FALSE, AncientForest_EventScript_BagFull
	goto AncientForest_EventScript_ConfrontationSpawn
AncientForest_EventScript_CheckRelicSpaceFlag:
	checkitemspace ITEM_INFERNAPE_RELIC
	goto_if_eq VAR_RESULT, FALSE, AncientForest_EventScript_BagFull
AncientForest_EventScript_BagFull::
	msgbox AncientForest_Text_BagFull, MSGBOX_DEFAULT
	closemessage
	cinematic_move LOCALID_PLAYER, Cinematic_Movement_StepDown2
	releaseall
	end

AncientForest_EventScript_ConfrontationSpawn::
	call Common_EventScript_SetupRivalGfxId
	call Common_EventScript_SetupThirdTrainerCameo
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_BLUE, FLAG_HIDE_ANCIENT_FOREST_BLUE, 15, 12
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_THIRD, FLAG_HIDE_ANCIENT_FOREST_THIRD, 16, 12
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_OWNER_MON, FLAG_HIDE_ANCIENT_FOREST_OWNER_MON, 17, 10
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_RILLABOOM, FLAG_HIDE_ANCIENT_FOREST_RILLABOOM, 18, 8
	setvar VAR_0x8005, TRAINER_RILLABOOM
	checktrainerflag VAR_0x8005
	goto_if TRUE, AncientForest_EventScript_AfterBattle
	playbgm MUS_ENCOUNTER_INTENSE, FALSE
	playmoncry SPECIES_RILLABOOM, CRY_MODE_ENCOUNTER
	waitmoncry
	cinematic_shake 2, 2, 8, 4
	msgbox AncientForest_Text_RillaboomChallenge, MSGBOX_DEFAULT
	closemessage
	call AncientForest_EventScript_SayOwnerAnswers
	call AncientForest_EventScript_StartBattle
	end

AncientForest_EventScript_StartBattle::
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_PLAYER, AncientForest_EventScript_BattleSolo
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_BLUE, AncientForest_EventScript_BattleBlue
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, AncientForest_EventScript_BattleLeaf
	goto AncientForest_EventScript_BattleRed

AncientForest_EventScript_BattleSolo::
	trainerbattle_no_intro TRAINER_RILLABOOM, AncientForest_Text_RillaboomDefeated
	setvar VAR_0x8005, TRAINER_RILLABOOM
	checktrainerflag VAR_0x8005
	goto_if FALSE, AncientForest_EventScript_SoloLost
	goto AncientForest_EventScript_AfterBattle

AncientForest_EventScript_BattleBlue::
	multi_2_vs_1 TRAINER_RILLABOOM, AncientForest_Text_RillaboomDefeated, PARTNER_BLUE_STORY
	goto_if_ne VAR_RESULT, 1, AncientForest_EventScript_MultiLost
	goto AncientForest_EventScript_AfterBattle

AncientForest_EventScript_BattleLeaf::
	multi_2_vs_1 TRAINER_RILLABOOM, AncientForest_Text_RillaboomDefeated, PARTNER_LEAF_STORY
	goto_if_ne VAR_RESULT, 1, AncientForest_EventScript_MultiLost
	goto AncientForest_EventScript_AfterBattle

AncientForest_EventScript_BattleRed::
	multi_2_vs_1 TRAINER_RILLABOOM, AncientForest_Text_RillaboomDefeated, PARTNER_RED_STORY
	goto_if_ne VAR_RESULT, 1, AncientForest_EventScript_MultiLost
	goto AncientForest_EventScript_AfterBattle

AncientForest_EventScript_SoloLost::
	releaseall
	end

@ Multi battle losses return to the field without a whiteout. Put the player
@ outside the trigger line and leave the state at 1 so the battle can retry.
AncientForest_EventScript_MultiLost::
	playbgm MUS_PETALBURG_WOODS, FALSE
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_RILLABOOM, FLAG_HIDE_ANCIENT_FOREST_RILLABOOM
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_BLUE, FLAG_HIDE_ANCIENT_FOREST_BLUE
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_THIRD, FLAG_HIDE_ANCIENT_FOREST_THIRD
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_OWNER_MON, FLAG_HIDE_ANCIENT_FOREST_OWNER_MON
	msgbox AncientForest_Text_MultiLost, MSGBOX_DEFAULT
	closemessage
	cinematic_move LOCALID_PLAYER, Cinematic_Movement_StepDown2
	releaseall
	end

@ Phase F-G: the relic is discovered BEFORE reconciliation. Only then does the
@ reigning Infernape lift Rillaboom to its feet and shake hands.
AncientForest_EventScript_AfterBattle::
	settrainerflag TRAINER_RILLABOOM
	playbgm MUS_PETALBURG_WOODS, FALSE
	msgbox AncientForest_Text_RillaboomFalls, MSGBOX_DEFAULT
	closemessage
	cinematic_sparkle 18, 7
	cinematic_flash_white
	playfanfare MUS_OBTAIN_ITEM
	waitfanfare
	msgbox AncientForest_Text_RelicDiscovered, MSGBOX_DEFAULT
	closemessage
	call Cinematic_EventScript_FlashAndShake
	msgbox AncientForest_Text_RelicSource, MSGBOX_DEFAULT
	closemessage
	special InfernapeStory_GetOwnerSpecial
	copyvar VAR_0x8004, VAR_RESULT
	special InfernapeStory_AwardRelicSpecial
	goto_if_eq VAR_RESULT, FALSE, AncientForest_EventScript_BagFull
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_PLAYER, AncientForest_EventScript_RelicToPlayer
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_BLUE, AncientForest_EventScript_RelicBlueText
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, AncientForest_EventScript_RelicLeafText
	goto AncientForest_EventScript_RelicRedText

AncientForest_EventScript_RelicToPlayer::
	msgbox AncientForest_Text_RelicPlayerGot, MSGBOX_DEFAULT
	closemessage
	goto AncientForest_EventScript_Reconciliation

AncientForest_EventScript_RelicBlueText::
	msgbox AncientForest_Text_RelicBlueKeeps, MSGBOX_DEFAULT
	closemessage
	goto AncientForest_EventScript_Reconciliation

AncientForest_EventScript_RelicLeafText::
	msgbox AncientForest_Text_RelicLeafKeeps, MSGBOX_DEFAULT
	closemessage
	goto AncientForest_EventScript_Reconciliation

AncientForest_EventScript_RelicRedText::
	msgbox AncientForest_Text_RelicRedKeeps, MSGBOX_DEFAULT
	closemessage
	goto AncientForest_EventScript_Reconciliation

AncientForest_EventScript_Reconciliation::
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_INFERNAPE, FLAG_HIDE_ANCIENT_FOREST_INFERNAPE, 14, 8
	applymovement LOCALID_ANCIENT_FOREST_INFERNAPE, AncientForest_Movement_ChampionApproach
	waitmovement 0
	playmoncry SPECIES_INFERNAPE, CRY_MODE_ENCOUNTER
	waitmoncry
	msgbox AncientForest_Text_ChampionApproaches, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ANCIENT_FOREST_RILLABOOM, AncientForest_Movement_RillaboomRises
	waitmovement 0
	msgbox AncientForest_Text_InfernapeLifts, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ANCIENT_FOREST_INFERNAPE, Common_Movement_WalkInPlaceFasterRight
	applymovement LOCALID_ANCIENT_FOREST_RILLABOOM, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	cinematic_sparkle 18, 8
	cinematic_flash_white
	call Cinematic_EventScript_FlashAndShake
	playmoncry SPECIES_INFERNAPE, CRY_MODE_NORMAL
	waitmoncry
	playmoncry SPECIES_RILLABOOM, CRY_MODE_NORMAL
	waitmoncry
	msgbox AncientForest_Text_Handshake, MSGBOX_DEFAULT
	closemessage
	msgbox AncientForest_Text_RivalryEnds, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_INFERNAPE_STORY_DONE
	setvar VAR_INFERNAPE_STORY_STATE, 2
	cinematic_fade_out
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_BLUE, FLAG_HIDE_ANCIENT_FOREST_BLUE
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_THIRD, FLAG_HIDE_ANCIENT_FOREST_THIRD
	cinematic_despawn_actor LOCALID_ANCIENT_FOREST_OWNER_MON, FLAG_HIDE_ANCIENT_FOREST_OWNER_MON
	cinematic_spawn_actor LOCALID_ANCIENT_FOREST_INFERNAPE, FLAG_HIDE_ANCIENT_FOREST_INFERNAPE, 5, 8
	cinematic_fade_in
	cinematic_end

AncientForest_EventScript_RillaboomObject::
	lock
	faceplayer
	msgbox AncientForest_Text_RillaboomPeace, MSGBOX_DEFAULT
	release
	end

AncientForest_EventScript_InfernapeObject::
	lock
	faceplayer
	msgbox AncientForest_Text_InfernapePeace, MSGBOX_DEFAULT
	release
	end

@ Shared dialogue branches.
AncientForest_EventScript_SayThirdLine::
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, AncientForest_EventScript_SayThirdLineLeaf
	msgbox AncientForest_Text_ThirdTaskRed, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayThirdLineLeaf::
	msgbox AncientForest_Text_ThirdTaskLeaf, MSGBOX_DEFAULT
	closemessage
	return

AncientForest_EventScript_SayOwnerBurstOut::
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_PLAYER, AncientForest_EventScript_SayBurstPlayer
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_BLUE, AncientForest_EventScript_SayBurstBlue
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, AncientForest_EventScript_SayBurstLeaf
	msgbox AncientForest_Text_BurstOutRed, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayBurstPlayer::
	msgbox AncientForest_Text_BurstOutPlayer, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayBurstBlue::
	msgbox AncientForest_Text_BurstOutBlue, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayBurstLeaf::
	msgbox AncientForest_Text_BurstOutLeaf, MSGBOX_DEFAULT
	closemessage
	return

AncientForest_EventScript_SayThirdReacts::
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, AncientForest_EventScript_SayThirdReactsLeaf
	msgbox AncientForest_Text_ThirdReactsRed, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayThirdReactsLeaf::
	msgbox AncientForest_Text_ThirdReactsLeaf, MSGBOX_DEFAULT
	closemessage
	return

AncientForest_EventScript_SayOwnerAnswers::
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_PLAYER, AncientForest_EventScript_SayAnswerPlayer
	goto_if_eq VAR_0x8004, INFERNAPE_OWNER_BLUE, AncientForest_EventScript_SayAnswerBlue
	checkplayergender
	goto_if_eq VAR_RESULT, MALE, AncientForest_EventScript_SayAnswerLeaf
	msgbox AncientForest_Text_AnswerRed, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayAnswerPlayer::
	msgbox AncientForest_Text_AnswerPlayer, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayAnswerBlue::
	msgbox AncientForest_Text_AnswerBlue, MSGBOX_DEFAULT
	closemessage
	return
AncientForest_EventScript_SayAnswerLeaf::
	msgbox AncientForest_Text_AnswerLeaf, MSGBOX_DEFAULT
	closemessage
	return

AncientForest_Movement_OwnerInfernapeRuns:
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_right
	walk_fast_right
	walk_fast_up
	step_end

AncientForest_Movement_BlueFollow:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	step_end

AncientForest_Movement_ThirdFollow:
	walk_up
	walk_up
	walk_up
	walk_right
	walk_right
	walk_right
	walk_right
	walk_up
	walk_up
	step_end

AncientForest_Movement_PlayerFollow:
	walk_up
	walk_up
	walk_up
	step_end

AncientForest_Movement_ChampionApproach:
	walk_fast_right
	walk_fast_right
	walk_fast_right
	step_end

AncientForest_Movement_RillaboomRises:
	emote_exclamation_mark
	delay_16
	delay_16
	walk_in_place_faster_left
	step_end

AncientForest_Text_Sealed:
	.string "A strange seal bars the way.\n"
	.string "Only a trainer with six BADGES who\l"
	.string "walks the SINNOH path may enter.$"

AncientForest_Text_BirchTask:
	.string "BLUE: PROF. BIRCH asked the three of\n"
	.string "us to survey the ANCIENT FOREST\l"
	.string "beyond ROUTE 121.\p"
	.string "Stay alert. This place is old.$"

AncientForest_Text_ThirdTaskLeaf:
	.string "LEAF: Two POKéMON territories,\n"
	.string "right? I can feel eyes on us.$"

AncientForest_Text_ThirdTaskRed:
	.string "RED: Two POKéMON territories,\n"
	.string "right? I can feel eyes on us.$"

AncientForest_Text_TwoTerritories:
	.string "The trees divide the forest in two.\p"
	.string "The west belongs to the INFERNAPE\n"
	.string "line. The east belongs to the\l"
	.string "RILLABOOM line.$"

AncientForest_Text_InheritedRivalry:
	.string "Each generation raises a new champion.\n"
	.string "The title and the old grudge pass\l"
	.string "down to the next champion.\p"
	.string "For centuries, the INFERNAPE champion\n"
	.string "has trespassed east to duel the\l"
	.string "RILLABOOM champion.$"

AncientForest_Text_BabyHostility:
	.string "The hostility runs deep.\n"
	.string "Even CHIMCHAR and GROOKEY inherit it.$"

AncientForest_Text_BurstOutPlayer:
	.string "Your INFERNAPE burst out of its\n"
	.string "POKé BALL without being called!$"

AncientForest_Text_BurstOutBlue:
	.string "BLUE: My INFERNAPE burst out of its\n"
	.string "POKé BALL without being called!$"

AncientForest_Text_BurstOutLeaf:
	.string "LEAF: My INFERNAPE burst out of its\n"
	.string "POKé BALL without being called!$"

AncientForest_Text_BurstOutRed:
	.string "RED: My INFERNAPE burst out of its\n"
	.string "POKé BALL without being called!$"

AncientForest_Text_BlueReacts:
	.string "BLUE: Hey! It is running into\n"
	.string "RILLABOOM territory!$"

AncientForest_Text_ThirdReactsLeaf:
	.string "LEAF: It did not wait for a command!\n"
	.string "We have to follow!$"

AncientForest_Text_ThirdReactsRed:
	.string "RED: It did not wait for a command!\n"
	.string "We have to follow!$"

AncientForest_Text_AllFollow:
	.string "The three trainers chase the INFERNAPE\n"
	.string "into the east territory.$"

AncientForest_Text_RillaboomChallenge:
	.string "The reigning RILLABOOM slams its drum\n"
	.string "and roars a challenge!$"

AncientForest_Text_AnswerPlayer:
	.string "Your INFERNAPE steps forward,\n"
	.string "answering the challenge!$"

AncientForest_Text_AnswerBlue:
	.string "BLUE: My INFERNAPE came here for\n"
	.string "this duel. I accept!$"

AncientForest_Text_AnswerLeaf:
	.string "LEAF: My INFERNAPE has to answer\n"
	.string "this. We fight together!$"

AncientForest_Text_AnswerRed:
	.string "RED: My INFERNAPE has to answer\n"
	.string "this. We fight together!$"

AncientForest_Text_RillaboomDefeated:
	.string "RILLABOOM: ..."

AncientForest_Text_MultiLost:
	.string "The reigning RILLABOOM holds its\n"
	.string "ground. You are pushed back.$"

AncientForest_Text_RillaboomFalls:
	.string "The reigning RILLABOOM sinks to\n"
	.string "one knee, beaten.$"

AncientForest_Text_RelicDiscovered:
	.string "Deep in the arena roots, a warm\n"
	.string "light appears…\p"
	.string "The INFERNAPE RELIC is revealed!$"

AncientForest_Text_RelicSource:
	.string "The relic pulses with old power.\n"
	.string "Its resonance washes over the\l"
	.string "forest. The centuries of hate\l"
	.string "begin to lift from both lineages.$"

AncientForest_Text_RelicPlayerGot:
	.string "You obtained the INFERNAPE RELIC!$"

AncientForest_Text_RelicBlueKeeps:
	.string "BLUE takes the INFERNAPE RELIC.\n"
	.string "He will carry it for his INFERNAPE.$"

AncientForest_Text_RelicLeafKeeps:
	.string "LEAF takes the INFERNAPE RELIC.\n"
	.string "She will carry it for her INFERNAPE.$"

AncientForest_Text_RelicRedKeeps:
	.string "RED takes the INFERNAPE RELIC.\n"
	.string "He will carry it for his INFERNAPE.$"

AncientForest_Text_ChampionApproaches:
	.string "The reigning INFERNAPE of the west\n"
	.string "steps into the arena.$"

AncientForest_Text_InfernapeLifts:
	.string "The INFERNAPE reaches out and pulls\n"
	.string "RILLABOOM back to its feet.$"

AncientForest_Text_Handshake:
	.string "The two reigning champions clasp\n"
	.string "hands. The old enmity fades.$"

AncientForest_Text_RivalryEnds:
	.string "The centuries-long rivalry between\n"
	.string "the lineages finally ends.$"

AncientForest_Text_RillaboomPeace:
	.string "The reigning RILLABOOM drums softly.\n"
	.string "The forest is calm.$"

AncientForest_Text_InfernapePeace:
	.string "The reigning INFERNAPE bows its head.\n"
	.string "Peace now joins the two territories.$"

AncientForest_Text_BagFull:
	.string "Your BAG is full.\n"
	.string "Make room before the duel can begin.$"
