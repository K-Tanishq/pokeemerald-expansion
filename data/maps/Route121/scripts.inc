Route121_MapScripts::
	.byte 0

Route121_EventScript_Woman::
	msgbox Route121_Text_AheadLoomsMtPyre, MSGBOX_NPC
	end

Route121_EventScript_MtPyrePierSign::
	msgbox Route121_Text_MtPyrePierSign, MSGBOX_SIGN
	end

Route121_EventScript_SafariZoneSign::
	msgbox Route121_Text_SafariZoneSign, MSGBOX_SIGN
	end

Route121_EventScript_AncientForestSign::
	msgbox Route121_Text_AncientForestSign, MSGBOX_SIGN
	end

@ Warden at the ANCIENT FOREST gateway. He is the source of the initial lore
@ and controls entry. Badge 6 and the new-system marker gate the forest.
Route121_EventScript_AncientForestWarden::
	lock
	faceplayer
	goto_if_unset FLAG_SYSTEM_NEW_SINNOH, Route121_EventScript_WardenRefuse
	goto_if_unset FLAG_BADGE06_GET, Route121_EventScript_WardenRefuse
	goto_if_set FLAG_INFERNAPE_STORY_DONE, Route121_EventScript_WardenAfterStory
	goto_if_set FLAG_INFERNAPE_STORY_WARDEN_MET, Route121_EventScript_WardenReminder
	msgbox Route121_Text_WardenWarningTerritories, MSGBOX_DEFAULT
	closemessage
	msgbox Route121_Text_WardenWarningChampions, MSGBOX_DEFAULT
	closemessage
	msgbox Route121_Text_WardenWarningDanger, MSGBOX_DEFAULT
	closemessage
	setflag FLAG_INFERNAPE_STORY_WARDEN_MET
	goto Route121_EventScript_WardenAskEntry

Route121_EventScript_WardenReminder::
	msgbox Route121_Text_WardenReminder, MSGBOX_DEFAULT
	closemessage
	goto Route121_EventScript_WardenAskEntry

Route121_EventScript_WardenAfterStory::
	msgbox Route121_Text_WardenAfterStory, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route121_EventScript_WardenDeclineAfterStory
	goto Route121_EventScript_WardenEnter

Route121_EventScript_WardenAskEntry::
	msgbox Route121_Text_WardenAskEntry, MSGBOX_YESNO
	goto_if_eq VAR_RESULT, NO, Route121_EventScript_WardenDecline

Route121_EventScript_WardenEnter::
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_ANCIENT_FOREST, 12, 18
	waitstate
	release
	end

Route121_EventScript_WardenDeclineAfterStory::
	msgbox Route121_Text_WardenDeclineAfterStory, MSGBOX_DEFAULT
	closemessage
	release
	end

Route121_EventScript_WardenDecline::
	msgbox Route121_Text_WardenDecline, MSGBOX_DEFAULT
	closemessage
	release
	end

Route121_EventScript_WardenRefuse::
	msgbox Route121_Text_WardenRefuse, MSGBOX_DEFAULT
	closemessage
	release
	end

Route121_EventScript_AquaGruntsMoveOut::
	lockall
	playbgm MUS_ENCOUNTER_AQUA, FALSE
	applymovement LOCALID_ROUTE121_GRUNT_2, Common_Movement_WalkInPlaceRight
	waitmovement 0
	msgbox Route121_Text_OkayMoveOutToMtPyre, MSGBOX_DEFAULT
	closemessage
	applymovement LOCALID_ROUTE121_GRUNT_1, Route121_Movement_Grunt1Exit
	applymovement LOCALID_ROUTE121_GRUNT_2, Route121_Movement_Grunt2Exit
	applymovement LOCALID_ROUTE121_GRUNT_3, Route121_Movement_Grunt3Exit
	waitmovement 0
	fadedefaultbgm
	removeobject LOCALID_ROUTE121_GRUNT_1
	removeobject LOCALID_ROUTE121_GRUNT_2
	removeobject LOCALID_ROUTE121_GRUNT_3
	setvar VAR_ROUTE121_STATE, 1
	releaseall
	end

Route121_Movement_Grunt1Exit:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

Route121_Movement_Grunt2Exit:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

Route121_Movement_Grunt3Exit:
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	walk_down
	step_end

Route121_EventScript_Vanessa::
	trainerbattle_single TRAINER_VANESSA, Route121_Text_VanessaIntro, Route121_Text_VanessaDefeat
	msgbox Route121_Text_VanessaPostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Walter::
	trainerbattle_single TRAINER_WALTER_1, Route121_Text_WalterIntro, Route121_Text_WalterDefeat, Route121_EventScript_RegisterWalter
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route121_EventScript_RematchWalter
	msgbox Route121_Text_WalterPostBattle, MSGBOX_DEFAULT
	release
	end

Route121_EventScript_RegisterWalter::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route121_Text_WalterRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_WALTER_1
	release
	end

Route121_EventScript_RematchWalter::
	trainerbattle_rematch TRAINER_WALTER_1, Route121_Text_WalterRematchIntro, Route121_Text_WalterRematchDefeat
	msgbox Route121_Text_WalterPostRematch, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Tammy::
	trainerbattle_single TRAINER_TAMMY, Route121_Text_TammyIntro, Route121_Text_TammyDefeat
	msgbox Route121_Text_TammyPostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Kate::
	trainerbattle_double TRAINER_KATE_AND_JOY, Route121_Text_KateIntro, Route121_Text_KateDefeat, Route121_Text_KateNotEnoughMons
	msgbox Route121_Text_KatePostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Joy::
	trainerbattle_double TRAINER_KATE_AND_JOY, Route121_Text_JoyIntro, Route121_Text_JoyDefeat, Route121_Text_JoyNotEnoughMons
	msgbox Route121_Text_JoyPostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Jessica::
	trainerbattle_single TRAINER_JESSICA_1, Route121_Text_JessicaIntro, Route121_Text_JessicaDefeat, Route121_EventScript_RegisterJessica
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route121_EventScript_RematchJessica
	msgbox Route121_Text_JessicaPostBattle, MSGBOX_DEFAULT
	release
	end

Route121_EventScript_RegisterJessica::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route121_Text_JessicaRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_JESSICA_1
	release
	end

Route121_EventScript_RematchJessica::
	trainerbattle_rematch TRAINER_JESSICA_1, Route121_Text_JessicaRematchIntro, Route121_Text_JessicaRematchDefeat
	msgbox Route121_Text_JessicaPostRematch, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Cale::
	trainerbattle_single TRAINER_CALE, Route121_Text_CaleIntro, Route121_Text_CaleDefeat
	msgbox Route121_Text_CalePostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Myles::
	trainerbattle_single TRAINER_MYLES, Route121_Text_MylesIntro, Route121_Text_MylesDefeat
	msgbox Route121_Text_MylesPostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Pat::
	trainerbattle_single TRAINER_PAT, Route121_Text_PatIntro, Route121_Text_PatDefeat
	msgbox Route121_Text_PatPostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Marcel::
	trainerbattle_single TRAINER_MARCEL, Route121_Text_MarcelIntro, Route121_Text_MarcelDefeat
	msgbox Route121_Text_MarcelPostBattle, MSGBOX_AUTOCLOSE
	end

Route121_EventScript_Cristin::
	trainerbattle_single TRAINER_CRISTIN_1, Route121_Text_CristinIntro, Route121_Text_CristinDefeat, Route121_EventScript_RegisterCristin
	specialvar VAR_RESULT, ShouldTryRematchBattle
	goto_if_eq VAR_RESULT, TRUE, Route121_EventScript_RematchCristin
	msgbox Route121_Text_CristinPostBattle, MSGBOX_DEFAULT
	release
	end

Route121_EventScript_RegisterCristin::
	special PlayerFaceTrainerAfterBattle
	waitmovement 0
	msgbox Route121_Text_CristinRegister, MSGBOX_DEFAULT
	register_matchcall TRAINER_CRISTIN_1
	release
	end

Route121_EventScript_RematchCristin::
	trainerbattle_rematch TRAINER_CRISTIN_1, Route121_Text_CristinRematchIntro, Route121_Text_CristinRematchDefeat
	msgbox Route121_Text_CristinPostRematch, MSGBOX_AUTOCLOSE
	end

Route121_Text_OkayMoveOutToMtPyre:
	.string "Okay!\n"
	.string "We're to move out to MT. PYRE!$"

Route121_Text_AheadLoomsMtPyre:
	.string "Ahead looms MT. PYRE…\p"
	.string "It is a natural monument to the spirits \n"
	.string "of departed POKéMON…$"

Route121_Text_MtPyrePierSign:
	.string "MT. PYRE PIER\p"
	.string "…The sign is old and worn out.\n"
	.string "The words are barely legible…$"

Route121_Text_SafariZoneSign:
	.string "“Filled with rare POKéMON!”\n"
	.string "SAFARI ZONE$"

Route121_Text_AncientForestSign:
	.string "ANCIENT FOREST\p"
	.string "An old path winds between the trees.\n"
	.string "Something stirs deep inside…$"

Route121_Text_WardenWarningTerritories:
	.string "This forest is split in two.\p"
	.string "The west belongs to the INFERNAPE\n"
	.string "line. The east belongs to the\l"
	.string "RILLABOOM line.$"

Route121_Text_WardenWarningChampions:
	.string "Each line has a reigning champion.\n"
	.string "The title passes from one generation\l"
	.string "to the next.\p"
	.string "For generations the INFERNAPE champion\n"
	.string "has trespassed east to challenge\l"
	.string "the RILLABOOM champion.$"

Route121_Text_WardenWarningDanger:
	.string "That hostility has spread even to\n"
	.string "baby CHIMCHAR and GROOKEY.\p"
	.string "The forest is dangerous. Do not\n"
	.string "enter it casually.$"

Route121_Text_WardenReminder:
	.string "The forest is dangerous. The two\n"
	.string "territories still hold their old\l"
	.string "grudge. Do you wish to enter?$"

Route121_Text_WardenAskEntry:
	.string "Will you enter the ANCIENT FOREST?$"

Route121_Text_WardenDecline:
	.string "Then stay on the path outside.\n"
	.string "Come back when you are ready.$"

Route121_Text_WardenAfterStory:
	.string "The forest is peaceful now.\n"
	.string "The two lineages have made peace.\l"
	.string "Would you like to visit again?$"

Route121_Text_WardenDeclineAfterStory:
	.string "The forest will be here when\n"
	.string "you return.$"

Route121_Text_WardenRefuse:
	.string "Stay out. The forest is dangerous,\n"
	.string "and you are not ready.\p"
	.string "Only a trainer walking the SINNOH\n"
	.string "path with six BADGES may enter.$"

