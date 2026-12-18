EventScript_MegaStone_Sense::
	msgbox Text_MegaStone_Sense, MSGBOX_DEFAULT
	closemessage
	special MegaStone_ScriptDone
	end

EventScript_MegaStone_Discovered::
	msgbox Text_MegaStone_Discovered, MSGBOX_DEFAULT
	closemessage
	special MegaStone_ScriptDone
	end

EventScript_MegaStone_BlockerPrompt::
	lockall
	msgbox Text_MegaStone_BlockerPrompt, MSGBOX_YESNO
	copyvar VAR_0x8004, VAR_RESULT
	special MegaStone_BlockerPromptResult
	special MegaStone_ScriptDone
	releaseall
	end

EventScript_MegaStone_NoMeans::
	lockall
	msgbox Text_MegaStone_NoMeans, MSGBOX_DEFAULT
	special MegaStone_ScriptDone
	releaseall
	end

EventScript_MegaStone_Collect::
	lockall
	special MegaStone_AttemptCollect
	goto_if_eq VAR_RESULT, TRUE, EventScript_MegaStone_CollectSuccess
	msgbox Text_MegaStone_BagFull, MSGBOX_DEFAULT
	releaseall
	end

EventScript_MegaStone_CollectSuccess::
	special MegaStone_BufferCollectedItemName
	msgbox Text_MegaStone_FoundItem, MSGBOX_DEFAULT
	releaseall
	end

Text_MegaStone_Sense:
	.string "Your {STR_VAR_1} sensed something and\n"
	.string "has started behaving strangely!$"

Text_MegaStone_Discovered:
	.string "Your {STR_VAR_1} discovered\n"
	.string "something!$"

Text_MegaStone_BlockerPrompt:
	.string "{STR_VAR_1} is attracted towards this area,\n"
	.string "would you chose to ignore and come back later?$"

Text_MegaStone_NoMeans:
	.string "You have no means to go through this,\n"
	.string "you have to come again later.$"

Text_MegaStone_FoundItem:
	.string "You found {STR_VAR_1}!$"

Text_MegaStone_BagFull:
	.string "The BAG is full.\n"
	.string "The stone was left where it is.$"
