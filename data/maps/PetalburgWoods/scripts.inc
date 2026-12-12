PetalburgWoods_MapScripts::
	map_script MAP_SCRIPT_ON_TRANSITION, PetalburgWoods_OnTransition
	.byte 0

@ The rival object uses OBJ_EVENT_GFX_VAR_0, so its sprite must be chosen before the
@ map's objects are created. The rival is hidden until the story scene spawns it.
PetalburgWoods_OnTransition:
	call Common_EventScript_SetupRivalGfxId
	setflag FLAG_HIDE_PETALBURG_WOODS_RIVAL
	end

PetalburgWoods_EventScript_DevonResearcherLeft::
	lockall
	call PetalburgWoods_EventScript_StoryResetActors
	call PetalburgWoods_EventScript_DevonResearcherIntro
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherApproachPlayerLeft
	waitmovement 0
	msgbox PetalburgWoods_Text_HaveYouSeenShroomish, MSGBOX_DEFAULT
	closemessage
	playbgm MUS_ENCOUNTER_AQUA, FALSE
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaEntrance
	waitmovement 0
	msgbox PetalburgWoods_Text_IWasGoingToAmbushYou, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaApproachResearcherLeft
	waitmovement 0
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	msgbox PetalburgWoods_Text_HandOverThosePapers, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherFleeToPlayerLeft
	waitmovement 0
	msgbox PetalburgWoods_Text_YouHaveToHelpMe, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaApproachPlayer
	waitmovement 0
	msgbox PetalburgWoods_Text_NoOneCrossesTeamAqua, MSGBOX_DEFAULT
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_BeginEncounter
	@ A retry after a solo loss brings the rival in as the AI partner.
	setvar VAR_0x8004, EVIL_ENCOUNTER_PETALBURG_WOODS
	special StorySys_GetEncounterState
	goto_if_eq VAR_RESULT, EVIL_ENC_SOLO_LOST, PetalburgWoods_EventScript_StoryAssistLeft
	@ Arm the loss scene for both friendship branches: the rival either joins the
	@ retry or runs the capture scene after the loss.
	special StorySys_EnableLossScene
	trainerbattle_no_intro TRAINER_GRUNT_PETALBURG_WOODS, PetalburgWoods_Text_YoureKiddingMe
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	checktrainerflag VAR_0x8004
	goto_if FALSE, PetalburgWoods_EventScript_StoryLost
	setvar VAR_0x8004, EVIL_OUTCOME_SOLO
	call PetalburgWoods_EventScript_StoryCompleteEncounter
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaBackOff
	waitmovement 0
	call PetalburgWoods_EventScript_DevonResearcherPostBattle
	applymovement LOCALID_PLAYER, PetalburgWoods_Movement_WatchResearcherLeave
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherExitLeft
	waitmovement 0
	goto PetalburgWoods_EventScript_RemoveDevonResearcher
	end

PetalburgWoods_EventScript_DevonResearcherRight::
	lockall
	call PetalburgWoods_EventScript_StoryResetActors
	call PetalburgWoods_EventScript_DevonResearcherIntro
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherApproachPlayerRight
	waitmovement 0
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterLeft
	waitmovement 0
	msgbox PetalburgWoods_Text_HaveYouSeenShroomish, MSGBOX_DEFAULT
	closemessage
	playbgm MUS_ENCOUNTER_AQUA, FALSE
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaEntrance
	waitmovement 0
	msgbox PetalburgWoods_Text_IWasGoingToAmbushYou, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaApproachResearcherRight
	waitmovement 0
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	msgbox PetalburgWoods_Text_HandOverThosePapers, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherFleeToPlayerRight
	waitmovement 0
	msgbox PetalburgWoods_Text_YouHaveToHelpMe, MSGBOX_DEFAULT
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterUp
	waitmovement 0
	msgbox PetalburgWoods_Text_NoOneCrossesTeamAqua, MSGBOX_DEFAULT
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_BeginEncounter
	@ A retry after a solo loss brings the rival in as the AI partner.
	setvar VAR_0x8004, EVIL_ENCOUNTER_PETALBURG_WOODS
	special StorySys_GetEncounterState
	goto_if_eq VAR_RESULT, EVIL_ENC_SOLO_LOST, PetalburgWoods_EventScript_StoryAssistRight
	@ Arm the loss scene for both friendship branches: the rival either joins the
	@ retry or runs the capture scene after the loss.
	special StorySys_EnableLossScene
	trainerbattle_no_intro TRAINER_GRUNT_PETALBURG_WOODS, PetalburgWoods_Text_YoureKiddingMe
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	checktrainerflag VAR_0x8004
	goto_if FALSE, PetalburgWoods_EventScript_StoryLost
	setvar VAR_0x8004, EVIL_OUTCOME_SOLO
	call PetalburgWoods_EventScript_StoryCompleteEncounter
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaBackOff
	waitmovement 0
	call PetalburgWoods_EventScript_DevonResearcherPostBattle
	applymovement LOCALID_PLAYER, PetalburgWoods_Movement_WatchResearcherLeave
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherExitRight
	waitmovement 0
	goto PetalburgWoods_EventScript_RemoveDevonResearcher
	end

PetalburgWoods_EventScript_DevonResearcherIntro::
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherLookAround
	waitmovement 0
	msgbox PetalburgWoods_Text_NotAOneToBeFound, MSGBOX_DEFAULT
	closemessage
	return

PetalburgWoods_EventScript_DevonResearcherPostBattle::
	msgbox PetalburgWoods_Text_YouveGotSomeNerve, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaRunAway
	waitmovement 0
	removeobject LOCALID_PETALBURG_WOODS_GRUNT
	applymovement LOCALID_PLAYER, Common_Movement_WalkInPlaceFasterDown
	waitmovement 0
	msgbox PetalburgWoods_Text_ThatWasAwfullyClose, MSGBOX_DEFAULT
	giveitem ITEM_GREAT_BALL
	goto_if_eq VAR_RESULT, FALSE, PetalburgWoods_EventScript_BagFull
	goto PetalburgWoods_EventScript_DevonResearcherFinish
	end

PetalburgWoods_EventScript_BagFull::
	msgbox PetalburgWoods_Text_YoureLoadedWithItems, MSGBOX_DEFAULT
	goto PetalburgWoods_EventScript_DevonResearcherFinish
	end

PetalburgWoods_EventScript_DevonResearcherFinish::
	msgbox PetalburgWoods_Text_TeamAquaAfterSomethingInRustboro, MSGBOX_DEFAULT
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherStartExit
	waitmovement 0
	msgbox PetalburgWoods_Text_ICantBeWastingTime, MSGBOX_DEFAULT
	closemessage
	return

PetalburgWoods_EventScript_RemoveDevonResearcher::
	removeobject LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE
	setflag FLAG_HIDE_PETALBURG_WOODS_RIVAL
	removeobject LOCALID_PETALBURG_WOODS_RIVAL
	setvar VAR_PETALBURG_WOODS_STATE, 1
	releaseall
	end

PetalburgWoods_Movement_DevonResearcherLookAround:
	face_up
	delay_16
	delay_4
	face_right
	delay_16
	delay_8
	face_left
	delay_16
	delay_8
	face_down
	delay_16
	face_right
	delay_16
	delay_8
	face_up
	delay_16
	step_end

PetalburgWoods_Movement_DevonResearcherExitLeft:
	walk_fast_right
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end

PetalburgWoods_Movement_DevonResearcherApproachPlayerLeft:
	delay_16
	face_player
	walk_down
	walk_down
	step_end

PetalburgWoods_Movement_DevonResearcherApproachPlayerRight:
	delay_16
	face_player
	walk_down
	walk_down
	walk_down
	walk_in_place_faster_right
	step_end

PetalburgWoods_Movement_DevonResearcherExitRight:
	walk_fast_left
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	step_end

PetalburgWoods_Movement_WatchResearcherLeave:
	delay_16
	delay_16
	walk_in_place_faster_up
	step_end

PetalburgWoods_Movement_DevonResearcherFleeToPlayerLeft:
	walk_fast_right
	walk_fast_down
	walk_fast_down
	walk_fast_left
	walk_in_place_faster_up
	step_end

PetalburgWoods_Movement_DevonResearcherFleeToPlayerRight:
	walk_fast_down
	walk_fast_right
	walk_in_place_faster_up
	step_end

PetalburgWoods_Movement_DevonResearcherStartExit:
	walk_in_place_faster_down
	delay_16
	delay_16
	delay_16
	delay_16
	delay_16
	face_up
	step_end

PetalburgWoods_Movement_AquaApproachResearcherLeft:
	walk_fast_down
	walk_fast_down
	step_end

PetalburgWoods_Movement_AquaBackOff:
	lock_facing_direction
	walk_up
	unlock_facing_direction
	step_end

PetalburgWoods_Movement_AquaRunAway:
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	walk_fast_up
	delay_16
	delay_16
	step_end

PetalburgWoods_Movement_AquaApproachResearcherRight:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	step_end

PetalburgWoods_Movement_AquaEntrance:
	walk_down
	walk_down
	delay_16
	delay_16
	step_end

PetalburgWoods_Movement_AquaApproachPlayer:
	walk_down
	step_end

PetalburgWoods_EventScript_Boy1::
	msgbox PetalburgWoods_Text_StayOutOfTallGrass, MSGBOX_NPC
	end

PetalburgWoods_EventScript_Boy2::
	msgbox PetalburgWoods_Text_HiddenItemsExplanation, MSGBOX_NPC
	end

PetalburgWoods_EventScript_Girl::
	lock
	faceplayer
	goto_if_set FLAG_RECEIVED_MIRACLE_SEED, PetalburgWoods_EventScript_ExplainMiracleSeed
	msgbox PetalburgWoods_Text_TryUsingThisItem, MSGBOX_DEFAULT
	giveitem ITEM_MIRACLE_SEED
	goto_if_eq VAR_RESULT, FALSE, Common_EventScript_ShowBagIsFull
	setflag FLAG_RECEIVED_MIRACLE_SEED
	release
	end

PetalburgWoods_EventScript_ExplainMiracleSeed::
	msgbox PetalburgWoods_Text_MiracleSeedExplanation, MSGBOX_DEFAULT
	release
	end

PetalburgWoods_EventScript_Sign1::
	msgbox PetalburgWoods_Text_TrainerTipsExperience, MSGBOX_SIGN
	end

PetalburgWoods_EventScript_Sign2::
	msgbox PetalburgWoods_Text_TrainerTipsPP, MSGBOX_SIGN
	end

PetalburgWoods_EventScript_Lyle::
	trainerbattle_single TRAINER_LYLE, PetalburgWoods_Text_GoBugPokemonTeam, PetalburgWoods_Text_ICouldntWin
	msgbox PetalburgWoods_Text_ImOutOfPokeBalls, MSGBOX_AUTOCLOSE
	end

PetalburgWoods_EventScript_James::
	trainerbattle_single TRAINER_JAMES_1, PetalburgWoods_Text_InstantlyPopularWithBugPokemon, PetalburgWoods_Text_CantBePopularIfILose, PetalburgWoods_EventScript_TryRegisterJames
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, PetalburgWoods_EventScript_JamesRematch
	setvar VAR_0x8004, TRAINER_JAMES_1
	specialvar VAR_RESULT, IsTrainerRegistered
	goto_if_eq VAR_RESULT, FALSE, PetalburgWoods_EventScript_TryRegisterJames2
	msgbox PetalburgWoods_Text_PeopleRespectYou, MSGBOX_DEFAULT
	release
	end

PetalburgWoods_EventScript_TryRegisterJames::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	goto_if_set FLAG_HAS_MATCH_CALL, PetalburgWoods_EventScript_RegisterJames
	release
	end

PetalburgWoods_EventScript_RegisterJames::
	msgbox PetalburgWoods_Text_IWantRematch1, MSGBOX_DEFAULT
	register_matchcall TRAINER_JAMES_1
	release
	end

PetalburgWoods_EventScript_TryRegisterJames2::
	goto_if_set FLAG_HAS_MATCH_CALL, PetalburgWoods_EventScript_RegisterJames2
	msgbox PetalburgWoods_Text_PeopleRespectYou, MSGBOX_DEFAULT
	release
	end

PetalburgWoods_EventScript_RegisterJames2::
	msgbox PetalburgWoods_Text_IWantRematch2, MSGBOX_DEFAULT
	register_matchcall TRAINER_JAMES_1
	release
	end

PetalburgWoods_EventScript_JamesRematch::
	trainerbattle_rematch TRAINER_JAMES_1, PetalburgWoods_Text_MyPokemonHaveGrown, PetalburgWoods_Text_CantBePopularIfLose
	msgbox PetalburgWoods_Text_IveBeenTrainingHard, MSGBOX_AUTOCLOSE
	end

PetalburgWoods_Text_NotAOneToBeFound:
	.string "Hmmm…\n"
	.string "Not a one to be found…$"

PetalburgWoods_Text_HaveYouSeenShroomish:
	.string "Hello, have you seen any POKéMON\n"
	.string "called SHROOMISH around here?\p"
	.string "I really love that POKéMON.$"

PetalburgWoods_Text_IWasGoingToAmbushYou:
	.string "I was going to ambush you, but you\n"
	.string "had to dawdle in PETALBURG WOODS\l"
	.string "forever, didn't you?\p"
	.string "I got sick of waiting, so here I am!$"

PetalburgWoods_Text_HandOverThosePapers:
	.string "You! DEVON RESEARCHER!\p"
	.string "Hand over those papers!$"

PetalburgWoods_Text_YouHaveToHelpMe:
	.string "Aiyeeeh!\p"
	.string "You're a POKéMON TRAINER, aren't you?\n"
	.string "You've got to help me, please!$"

PetalburgWoods_Text_NoOneCrossesTeamAqua:
	.string "Hunh? What do you think you're doing?\n"
	.string "What, you're going to protect him?\p"
	.string "No one who crosses TEAM AQUA\n"
	.string "gets any mercy, not even a kid!\p"
	.string "Come on and battle me!$"

PetalburgWoods_Text_YoureKiddingMe:
	.string "You're kidding me! You're tough!$"

PetalburgWoods_Text_YouveGotSomeNerve:
	.string "Grrr… You've got some nerve\n"
	.string "meddling with TEAM AQUA!\l"
	.string "Come on and battle me again!\p"
	.string "I wish I could say that, but I'm out of\n"
	.string "POKéMON…\p"
	.string "And, hey, we of TEAM AQUA are also\n"
	.string "after something in RUSTBORO.\p"
	.string "I'll let you go today!$"

PetalburgWoods_Text_ThatWasAwfullyClose:
	.string "Whew…\n"
	.string "That was awfully close!\p"
	.string "Thanks to you, he didn't rob me of\n"
	.string "these important papers.\p"
	.string "I know, I'll give you a GREAT BALL as\n"
	.string "my thanks!$"

PetalburgWoods_Text_TeamAquaAfterSomethingInRustboro:
	.string "Didn't that TEAM AQUA thug say\n"
	.string "they were after something in\l"
	.string "RUSTBORO, too?$"

PetalburgWoods_Text_ICantBeWastingTime:
	.string "Uh-oh! It's a crisis!\n"
	.string "I can't be wasting time!$"

PetalburgWoods_Text_YoureLoadedWithItems:
	.string "You're loaded with items.\n"
	.string "I can't give you this GREAT BALL.$"

PetalburgWoods_Text_GoBugPokemonTeam:
	.string "I caught a whole bunch of POKéMON!\p"
	.string "Go, go, go!\n"
	.string "My BUG POKéMON team!$"

PetalburgWoods_Text_ICouldntWin:
	.string "I have all these POKéMON,\n"
	.string "but I couldn't win…$"

PetalburgWoods_Text_ImOutOfPokeBalls:
	.string "I caught a bunch of POKéMON.\n"
	.string "Now I'm out of POKé BALLS.$"

PetalburgWoods_Text_InstantlyPopularWithBugPokemon:
	.string "If you take BUG POKéMON to school,\n"
	.string "you get to be instantly popular!$"

PetalburgWoods_Text_CantBePopularIfILose:
	.string "I can't be popular if I lose.$"

PetalburgWoods_Text_PeopleRespectYou:
	.string "If you have a big BUG POKéMON,\n"
	.string "people respect you for it.$"

PetalburgWoods_Text_IWantRematch1:
	.string "I want a rematch when my BUG\n"
	.string "POKéMON grow up!\p"
	.string "I'm registering you in my POKéNAV!$"

PetalburgWoods_Text_IWantRematch2:
	.string "I want a rematch when my BUG \n"
	.string "POKéMON grow up!\p"
	.string "I'm registering you in my POKéNAV!$"

PetalburgWoods_Text_MyPokemonHaveGrown:
	.string "My BUG POKéMON have grown.\n"
	.string "I'll be popular again.$"

PetalburgWoods_Text_CantBePopularIfLose:
	.string "I can't be popular if I lose.$"

PetalburgWoods_Text_IveBeenTrainingHard:
	.string "You get to be popular if you have\n"
	.string "strong POKéMON, right?\l"
	.string "So, I've been training hard.$"

PetalburgWoods_Text_StayOutOfTallGrass:
	.string "Yo, there!\n"
	.string "Your POKéMON doing okay?\p"
	.string "If your POKéMON are weak and you want\n"
	.string "to avoid battles, you should stay out\l"
	.string "of tall grass.$"

PetalburgWoods_Text_HiddenItemsExplanation:
	.string "Sometimes, there are things on the\n"
	.string "ground even if you can't see them.\p"
	.string "That's why I always check where I'm\n"
	.string "walking.$"

PetalburgWoods_Text_TryUsingThisItem:
	.string "Oh, neat!\n"
	.string "That's the BADGE from RUSTBORO GYM!\p"
	.string "You must be a TRAINER.\n"
	.string "You should try using this item.$"

PetalburgWoods_Text_MiracleSeedExplanation:
	.string "It's a MIRACLE SEED.\n"
	.string "If a POKéMON holds that item, its\l"
	.string "GRASS-type moves become stronger.\p"
	.string "Besides MIRACLE SEED, I think there are\n"
	.string "other convenient items for POKéMON\l"
	.string "to hold.$"

PetalburgWoods_Text_TrainerTipsExperience:
	.string "TRAINER TIPS\p"
	.string "Any POKéMON that appears even once\n"
	.string "in a battle is awarded EXP Points.\p"
	.string "To raise a weak POKéMON, put it at the\n"
	.string "left of the team list.\p"
	.string "As soon as a battle starts, switch it\n"
	.string "out. It will earn EXP Points without\l"
	.string "being exposed to any harm.$"

PetalburgWoods_Text_TrainerTipsPP:
	.string "TRAINER TIPS\p"
	.string "In addition to Hit Points (HP), POKéMON\n"
	.string "have Power Points (PP) that are used to\l"
	.string "make moves during battle.\p"
	.string "If a POKéMON runs out of PP, it must be\n"
	.string "taken to a POKéMON CENTER.$"

@ --- Story systems (Phase 4) -------------------------------------------------

@ Awards the active encounter once (outcome in VAR_0x8004) and sets the grunt's trainer
@ flag, so neither the solo nor the assisted battle can pay Renown twice.
PetalburgWoods_EventScript_StoryCompleteEncounter::
	settrainerflag TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_CompleteEncounter
	return

@ Retry after a solo loss: the rival joins as the AI partner in a 2-vs-1 battle.
@ StorySys_EnableRivalHelp validates the active encounter and the friendship band.
@ A multi battle loss returns to the field by itself, so the loss branch only records
@ the loss again; the trigger allows another retry until the encounter is won.
PetalburgWoods_EventScript_StoryAssistLeft::
	call PetalburgWoods_EventScript_StoryRivalArrive
	msgbox PetalburgWoods_Text_StoryRivalJoins, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_EnableRivalHelp
	goto_if_eq VAR_RESULT, FALSE, PetalburgWoods_EventScript_StoryAssistUnavailable
	multi_2_vs_1 TRAINER_GRUNT_PETALBURG_WOODS, PetalburgWoods_Text_YoureKiddingMe, PARTNER_RIVAL
	goto_if_ne VAR_RESULT, 1, PetalburgWoods_EventScript_StoryAssistedLost
	setvar VAR_0x8004, EVIL_OUTCOME_ASSISTED
	call PetalburgWoods_EventScript_StoryCompleteEncounter
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaBackOff
	waitmovement 0
	call PetalburgWoods_EventScript_DevonResearcherPostBattle
	applymovement LOCALID_PLAYER, PetalburgWoods_Movement_WatchResearcherLeave
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherExitLeft
	waitmovement 0
	goto PetalburgWoods_EventScript_RemoveDevonResearcher
	end

PetalburgWoods_EventScript_StoryAssistRight::
	call PetalburgWoods_EventScript_StoryRivalArrive
	msgbox PetalburgWoods_Text_StoryRivalJoins, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_EnableRivalHelp
	goto_if_eq VAR_RESULT, FALSE, PetalburgWoods_EventScript_StoryAssistUnavailable
	multi_2_vs_1 TRAINER_GRUNT_PETALBURG_WOODS, PetalburgWoods_Text_YoureKiddingMe, PARTNER_RIVAL
	goto_if_ne VAR_RESULT, 1, PetalburgWoods_EventScript_StoryAssistedLost
	setvar VAR_0x8004, EVIL_OUTCOME_ASSISTED
	call PetalburgWoods_EventScript_StoryCompleteEncounter
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaBackOff
	waitmovement 0
	call PetalburgWoods_EventScript_DevonResearcherPostBattle
	applymovement LOCALID_PLAYER, PetalburgWoods_Movement_WatchResearcherLeave
	applymovement LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, PetalburgWoods_Movement_DevonResearcherExitRight
	waitmovement 0
	goto PetalburgWoods_EventScript_RemoveDevonResearcher
	end

PetalburgWoods_EventScript_StoryAssistedLost::
	special StorySys_EncounterLost
	special HealPlayerParty
	setflag FLAG_HIDE_PETALBURG_WOODS_RIVAL
	removeobject LOCALID_PETALBURG_WOODS_RIVAL
	msgbox PetalburgWoods_Text_StoryRivalRetreat, MSGBOX_DEFAULT
	releaseall
	end

PetalburgWoods_EventScript_StoryAssistUnavailable::
	msgbox PetalburgWoods_Text_StoryRivalNotClose, MSGBOX_DEFAULT
	releaseall
	end

@ Loss branch. StorySys_EnableLossScene armed the no-whiteout flag before the battle,
@ so the script resumes here for both friendship bands and picks the rival branch.
PetalburgWoods_EventScript_StoryLost::
	setvar VAR_0x8004, STORY_CHAR_RIVAL
	special StorySys_GetFriendshipBand
	goto_if_ge VAR_RESULT, FRIENDSHIP_BAND_FRIENDLY, PetalburgWoods_EventScript_StoryRivalRescue
	goto PetalburgWoods_EventScript_StoryCapture

@ Returns both map actors to their authored ground tiles before every scene. Without
@ this reset a retry after a loss re-runs the scene with the grunt and the DEVON
@ researcher still standing on whatever tile the last scene left them on. Their
@ movements then cross the tree tiles west of the path and draw the researcher over
@ the tree tops.
PetalburgWoods_EventScript_StoryResetActors::
	setflag FLAG_HIDE_PETALBURG_WOODS_AQUA_GRUNT
	removeobject LOCALID_PETALBURG_WOODS_GRUNT
	setobjectxyperm LOCALID_PETALBURG_WOODS_GRUNT, 26, 17
	clearflag FLAG_HIDE_PETALBURG_WOODS_AQUA_GRUNT
	addobject LOCALID_PETALBURG_WOODS_GRUNT
	setflag FLAG_HIDE_PETALBURG_WOODS_DEVON_EMPLOYEE
	removeobject LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE
	setobjectxyperm LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE, 26, 20
	clearflag FLAG_HIDE_PETALBURG_WOODS_DEVON_EMPLOYEE
	addobject LOCALID_PETALBURG_WOODS_DEVON_EMPLOYEE
	call Common_EventScript_SetupRivalGfxId
	setflag FLAG_HIDE_PETALBURG_WOODS_RIVAL
	removeobject LOCALID_PETALBURG_WOODS_RIVAL
	return

@ Spawns the rival on the walkable corridor north of the clearing and walks the rival
@ down to the player. Both friendship routes use this, so the rival sprite is always
@ present when the rival speaks.
PetalburgWoods_EventScript_StoryRivalArrive::
	call Common_EventScript_SetupRivalGfxId
	setflag FLAG_HIDE_PETALBURG_WOODS_RIVAL
	removeobject LOCALID_PETALBURG_WOODS_RIVAL
	setobjectxyperm LOCALID_PETALBURG_WOODS_RIVAL, 27, 16
	clearflag FLAG_HIDE_PETALBURG_WOODS_RIVAL
	addobject LOCALID_PETALBURG_WOODS_RIVAL
	applymovement LOCALID_PETALBURG_WOODS_RIVAL, PetalburgWoods_Movement_RivalApproach
	waitmovement 0
	return

@ Friendly loss branch. The rival arrives in person, heals the party and starts the
@ rival-assisted battle at once, so the scene does not end on a dead message box.
PetalburgWoods_EventScript_StoryRivalRescue::
	special StorySys_EncounterLost
	special HealPlayerParty
	call PetalburgWoods_EventScript_StoryRivalArrive
	msgbox PetalburgWoods_Text_StoryRivalRescue, MSGBOX_DEFAULT
	closemessage
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_BeginEncounter
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_EnableRivalHelp
	goto_if_eq VAR_RESULT, FALSE, PetalburgWoods_EventScript_StoryAssistUnavailable
	multi_2_vs_1 TRAINER_GRUNT_PETALBURG_WOODS, PetalburgWoods_Text_YoureKiddingMe, PARTNER_RIVAL
	goto_if_ne VAR_RESULT, 1, PetalburgWoods_EventScript_StoryAssistedLost
	setvar VAR_0x8004, EVIL_OUTCOME_ASSISTED
	call PetalburgWoods_EventScript_StoryCompleteEncounter
	applymovement LOCALID_PETALBURG_WOODS_GRUNT, PetalburgWoods_Movement_AquaBackOff
	waitmovement 0
	call PetalburgWoods_EventScript_DevonResearcherPostBattle
	goto PetalburgWoods_EventScript_RemoveDevonResearcher
	end

@ Bad-friendship branch. The grunt drags the player to a holding cell. The cell scene
@ (data/maps/PetalburgWoods_Cell/scripts.inc) shows the player behind bars, the rival
@ beating the guard, the mockery and the warp to a POKéMON CENTER. The encounter is
@ completed here so a reload can never replay the capture.
PetalburgWoods_EventScript_StoryCapture::
	msgbox PetalburgWoods_Text_StoryGruntWins, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_HIDE_PETALBURG_WOODS_AQUA_GRUNT
	setflag FLAG_HIDE_PETALBURG_WOODS_DEVON_EMPLOYEE
	setvar VAR_PETALBURG_WOODS_STATE, 1
	setvar VAR_0x8004, EVIL_OUTCOME_CAPTURE
	call PetalburgWoods_EventScript_StoryCompleteEncounter
	fadescreen FADE_TO_BLACK
	warp MAP_PETALBURG_WOODS_CELL, 4, 3
	waitstate
	releaseall
	end

PetalburgWoods_Text_StoryRivalJoins:
	.string "RIVAL: You're not facing this one\n"
	.string "alone. Let's take them together!$"

PetalburgWoods_Text_StoryRivalRetreat:
	.string "RIVAL: We're outmatched!\n"
	.string "Fall back - I'll cover you!$"

PetalburgWoods_Text_StoryRivalNotClose:
	.string "You are not close enough to RIVAL\n"
	.string "for help in this battle.$"

PetalburgWoods_Text_StoryRivalRescue:
	.string "A familiar voice rings out through\n"
	.string "the trees…\p"
	.string "You're not facing this one alone!\n"
	.string "I'll cover you - get back in there!$"

PetalburgWoods_Text_StoryGruntWins:
	.string "AQUA GRUNT: Ha! Without your\n"
	.string "POKéMON, you're nothing!\p"
	.string "You're coming with me!$"

PetalburgWoods_Movement_RivalApproach:
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	walk_fast_down
	face_player
	step_end
