Debug_MessageEnd:
	waitmessage
	waitbuttonpress
	releaseall
	end

Debug_ShowFieldMessageStringVar4::
	special ShowFieldMessageStringVar4
	goto Debug_MessageEnd

Debug_CheatStart::
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_RESCUED_BIRCH
	setflag FLAG_HIDE_ROUTE_101_BIRCH_ZIGZAGOON_BATTLE
	setflag FLAG_ADVENTURE_STARTED
	clearflag FLAG_HIDE_LITTLEROOT_TOWN_BIRCHS_LAB_BIRCH
	setflag FLAG_HIDE_ROUTE_101_BIRCH_STARTERS_BAG
	setvar VAR_BIRCH_LAB_STATE, 2
	setvar VAR_ROUTE101_STATE, 3
	givemon SPECIES_TREECKO, 20, ITEM_NONE
	givemon SPECIES_TORCHIC, 20, ITEM_NONE
	givemon SPECIES_MUDKIP, 20, ITEM_NONE
	givemon SPECIES_WAILMER, 20, ITEM_NONE, move1 = MOVE_SURF, move2 = MOVE_WATERFALL, move3 = MOVE_DIVE, move4 = MOVE_STRENGTH
	givemon SPECIES_TROPIUS, 20, ITEM_NONE, move1 = MOVE_FLY, move2 = MOVE_CUT, move3 = MOVE_ROCK_SMASH, move4 = MOVE_FLASH
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_RECEIVED_POKEDEX_FROM_BIRCH
	setvar VAR_CABLE_CLUB_TUTORIAL_STATE, 2
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	setvar VAR_LITTLEROOT_TOWN_STATE, 4 @ 4: Received Running Shoes
	setvar VAR_LITTLEROOT_INTRO_STATE, 7 @ 7: Told to go meet rival
	setvar VAR_LITTLEROOT_HOUSES_STATE_BRENDAN, 2 @ 2: Met Rival's Mom (and is corresponding gender)
	setvar VAR_LITTLEROOT_HOUSES_STATE_MAY, 2 @ 2: Met Rival's Mom (and is corresponding gender)
	setvar VAR_LITTLEROOT_RIVAL_STATE, 4 @ 4: Received Pokedex
	setflag FLAG_RECEIVED_BIKE
	additem ITEM_ACRO_BIKE
	setvar VAR_BRINEY_HOUSE_STATE, 1
	setvar VAR_ROUTE116_STATE, 2
	setflag FLAG_HIDE_ROUTE_116_MR_BRINEY
	setflag FLAG_BADGE01_GET
	setflag FLAG_BADGE02_GET
	setflag FLAG_BADGE03_GET
	setflag FLAG_BADGE04_GET
	setflag FLAG_BADGE05_GET
	setflag FLAG_BADGE06_GET
	setflag FLAG_BADGE07_GET
	setflag FLAG_BADGE08_GET
	setflag FLAG_VISITED_LITTLEROOT_TOWN
	setflag FLAG_VISITED_OLDALE_TOWN
	setflag FLAG_VISITED_DEWFORD_TOWN
	setflag FLAG_VISITED_LAVARIDGE_TOWN
	setflag FLAG_VISITED_FALLARBOR_TOWN
	setflag FLAG_VISITED_VERDANTURF_TOWN
	setflag FLAG_VISITED_PACIFIDLOG_TOWN
	setflag FLAG_VISITED_PETALBURG_CITY
	setflag FLAG_VISITED_SLATEPORT_CITY
	setflag FLAG_VISITED_MAUVILLE_CITY
	setflag FLAG_VISITED_RUSTBORO_CITY
	setflag FLAG_VISITED_FORTREE_CITY
	setflag FLAG_VISITED_LILYCOVE_CITY
	setflag FLAG_VISITED_MOSSDEEP_CITY
	setflag FLAG_VISITED_SOOTOPOLIS_CITY
	setflag FLAG_VISITED_EVER_GRANDE_CITY
	setflag FLAG_LANDMARK_POKEMON_LEAGUE
	setflag FLAG_LANDMARK_BATTLE_FRONTIER
	clearflag FLAG_HIDE_BRINEYS_HOUSE_MR_BRINEY
	clearflag FLAG_HIDE_BRINEYS_HOUSE_PEEKO
	release
	end

Debug_CheatStartFrlg::
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_PALLET_LADY_NOT_BLOCKING_SIGN
	setflag FLAG_OPENED_START_MENU
	setflag FLAG_VISITED_OAKS_LAB
	setflag FLAG_BEAT_RIVAL_IN_OAKS_LAB
	givemon SPECIES_BULBASAUR, 20, ITEM_NONE
	givemon SPECIES_CHARMANDER, 20, ITEM_NONE
	givemon SPECIES_SQUIRTLE, 20, ITEM_NONE
	givemon SPECIES_PSYDUCK, 20, ITEM_NONE, move1 = MOVE_SURF, move2 = MOVE_WATERFALL, move3 = MOVE_STRENGTH, move4 = MOVE_ROCK_SMASH
	givemon SPECIES_FARFETCHD, 20, ITEM_NONE, move1 = MOVE_FLY, move2 = MOVE_CUT, move3 = MOVE_FLASH, move4 = MOVE_FURY_ATTACK
	clearflag FLAG_HIDE_OAK_IN_HIS_LAB
	setflag FLAG_HIDE_RIVAL_IN_LAB
	setvar VAR_MAP_SCENE_PALLET_TOWN_OAK, 1 @ prevents Oak scene when trying to enter Route 1
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setvar VAR_MAP_SCENE_PALLET_TOWN_PROFESSOR_OAKS_LAB, 6 @ state after handing in parcel and getting pokedex
	setvar VAR_MAP_SCENE_VIRIDIAN_CITY_MART, 2
	setvar VAR_MAP_SCENE_VIRIDIAN_CITY_OLD_MAN, 1
	setvar VAR_MAP_SCENE_PALLET_TOWN_RIVALS_HOUSE, 1
	setvar VAR_MAP_SCENE_ROUTE22, 1
	setvar VAR_MAP_SCENE_POKEMON_CENTER_TEALA, 1 @ end
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	setflag FLAG_SYS_B_DASH
	setflag FLAG_BADGE01_GET
	setflag FLAG_BADGE02_GET
	setflag FLAG_BADGE03_GET
	setflag FLAG_BADGE04_GET
	setflag FLAG_BADGE05_GET
	setflag FLAG_BADGE06_GET
	setflag FLAG_BADGE07_GET
	setflag FLAG_BADGE08_GET
	setflag FLAG_GOT_BIKE_VOUCHER
	setflag FLAG_GOT_BICYCLE
	additem ITEM_BICYCLE
	setflag FLAG_WORLD_MAP_PALLET_TOWN
	setflag FLAG_WORLD_MAP_VIRIDIAN_CITY
	setflag FLAG_WORLD_MAP_PEWTER_CITY
	setflag FLAG_WORLD_MAP_ROUTE4_POKEMON_CENTER_1F
	setflag FLAG_WORLD_MAP_CERULEAN_CITY
	setflag FLAG_WORLD_MAP_VERMILION_CITY
	setflag FLAG_WORLD_MAP_ROUTE10_POKEMON_CENTER_1F
	setflag FLAG_WORLD_MAP_LAVENDER_TOWN
	setflag FLAG_WORLD_MAP_CELADON_CITY
	setflag FLAG_WORLD_MAP_FUCHSIA_CITY
	setflag FLAG_WORLD_MAP_SAFFRON_CITY
	setflag FLAG_WORLD_MAP_CINNABAR_ISLAND
	setflag FLAG_WORLD_MAP_INDIGO_PLATEAU_EXTERIOR
	setflag FLAG_WORLD_MAP_ONE_ISLAND
	setflag FLAG_WORLD_MAP_TWO_ISLAND
	setflag FLAG_WORLD_MAP_THREE_ISLAND
	setflag FLAG_WORLD_MAP_FOUR_ISLAND
	setflag FLAG_WORLD_MAP_FIVE_ISLAND
	setflag FLAG_WORLD_MAP_SIX_ISLAND
	setflag FLAG_WORLD_MAP_SEVEN_ISLAND
	release
	end

Debug_FlagsNotSetOverworldConfigMessage::
	message Debug_FlagsNotSetOverworldConfigMessage_Text
	goto Debug_MessageEnd

Debug_FlagsNotSetOverworldConfigMessage_Text:
	.string "Feature unavailable!\n"
	.string "Please define a usable flag in:\l"
	.string "'include/config/overworld.h'!$"

Debug_FlagsNotSetBattleConfigMessage::
	message Debug_FlagsNotSetBattleConfigMessage_Text
	goto Debug_MessageEnd

Debug_FlagsNotSetBattleConfigMessage_Text:
	.string "Feature unavailable!\n"
	.string "Please define a usable flag in:\l"
	.string "'include/config/battle.h'!$"

Debug_VarsNotSetBattleConfigMessage::
	message Debug_VarsNotSetBattleConfigMessage_Text
	goto Debug_MessageEnd

Debug_VarsNotSetBattleConfigMessage_Text:
	.string "Feature unavailable!\n"
	.string "Please define a usable var in:\l"
	.string "'include/config/battle.h'!$"

Debug_BoxFilledMessage::
	message Debug_BoxFilledMessage_Text
	goto Debug_MessageEnd

Debug_BoxFilledMessage_Text:
	.string "Storage boxes filled!$"

Debug_EventScript_CheckEVs::
	lockall
	getpartysize
	goto_if_eq VAR_RESULT, 0, Debug_NoPokemon
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Debug_EventScript_CheckEVs_End
	callnative Script_GetChosenMonOffensiveEVs
	msgbox Debug_EventScript_Text_OffensiveEVs, MSGBOX_DEFAULT
	callnative Script_GetChosenMonDefensiveEVs
	msgbox Debug_EventScript_Text_DefensiveEVs, MSGBOX_DEFAULT
Debug_EventScript_CheckEVs_End::
	releaseall
	end

Debug_EventScript_Text_OffensiveEVs:
	.string "ATK EVs: {STR_VAR_1}, SPATK EVs: {STR_VAR_2}, SPEED EVs: {STR_VAR_3}$"

Debug_EventScript_Text_DefensiveEVs:
	.string "HP EVs: {STR_VAR_1}, DEF EVs: {STR_VAR_2}, SPDEF EVs: {STR_VAR_3}$"

Debug_EventScript_CheckIVs::
	lockall
	getpartysize
	goto_if_eq VAR_RESULT, 0, Debug_NoPokemon
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Debug_EventScript_CheckIVs_End
	callnative Script_GetChosenMonOffensiveIVs
	msgbox Debug_EventScript_Text_OffensiveIVs, MSGBOX_DEFAULT
	callnative Script_GetChosenMonDefensiveIVs
	msgbox Debug_EventScript_Text_DefensiveIVs, MSGBOX_DEFAULT
Debug_EventScript_CheckIVs_End::
	releaseall
	end

Debug_EventScript_Text_OffensiveIVs:
	.string "ATK IVs: {STR_VAR_1}, SPATK IVs: {STR_VAR_2}, SPEED IVs: {STR_VAR_3}$"

Debug_EventScript_Text_DefensiveIVs:
	.string "HP IVs: {STR_VAR_1}, DEF IVs: {STR_VAR_2}, SPDEF IVs: {STR_VAR_3}$"

Debug_EventScript_Script_1::
	release
	end

Debug_EventScript_Script_2::
	release
	end

Debug_EventScript_Script_3::
	release
	end

Debug_EventScript_Script_4::
	release
	end

Debug_EventScript_Script_5::
	release
	end

Debug_EventScript_Script_6::
	release
	end

Debug_EventScript_Script_7::
	release
	end

Debug_EventScript_Script_8::
	release
	end

Debug_CheckSaveBlock::
	callnative CheckSaveBlock1Size
	msgbox Debug_SaveBlock1Size, MSGBOX_DEFAULT
	callnative CheckSaveBlock2Size
	msgbox Debug_SaveBlock2Size, MSGBOX_DEFAULT
	callnative CheckSaveBlock3Size
	msgbox Debug_SaveBlock3Size, MSGBOX_DEFAULT
	callnative CheckPokemonStorageSize
	msgbox Debug_PokemonStorageSize, MSGBOX_DEFAULT
	release
	end

Debug_SaveBlock1Size::
	.string "SaveBlock1 size: {STR_VAR_1}b/{STR_VAR_2}b.\n"
	.string "Free space: {STR_VAR_3}b.$"

Debug_SaveBlock2Size::
	.string "SaveBlock2 size: {STR_VAR_1}b/{STR_VAR_2}b.\n"
	.string "Free space: {STR_VAR_3}b.$"

Debug_SaveBlock3Size::
	.string "SaveBlock3 size: {STR_VAR_1}b/{STR_VAR_2}b.\n"
	.string "Free space: {STR_VAR_3}b.$"

Debug_PokemonStorageSize::
	.string "{PKMN}Storage size: {STR_VAR_1}b/{STR_VAR_2}b.\n"
	.string "Free space: {STR_VAR_3}b.$"

Debug_CheckROMSpace::
	callnative CheckROMSize
	msgbox Debug_ROMSize, MSGBOX_DEFAULT
	release
	end

Debug_ROMSize::
	.string "ROM size: {STR_VAR_1}MB/32MB.\n"
	.string "Free space: {STR_VAR_2}MB.$"

Debug_HatchAnEgg::
	lockall
	getpartysize
	goto_if_eq VAR_RESULT, 0, Debug_NoPokemon
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Debug_HatchAnEgg_End
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_ne VAR_RESULT, SPECIES_EGG, DebugScript_HatchAnEgg_CantForceHatch
	special EggHatch
Debug_HatchAnEgg_End::
	releaseall
	end

Debug_NoPokemon::
	msgbox DebugScript_Text_EmptyParty, MSGBOX_DEFAULT
	releaseall
	end

DebugScript_HatchAnEgg_CantForceHatch::
	msgbox DebugScript_HatchAnEgg_Text_NotAnEgg, MSGBOX_DEFAULT
	releaseall
	end

DebugScript_Text_EmptyParty::
	.string "You have no Pokémon nor Eggs.$"

DebugScript_HatchAnEgg_Text_NotAnEgg::
	.string "That's not a Pokémon Egg.$"

DebugScript_ZeroDaycareMons::
	msgbox DebugText_DaycareNoPokemon, MSGBOX_DEFAULT
	releaseall
	end

DebugScript_OneDaycareMons::
	msgbox DebugText_DaycareOnePokemon, MSGBOX_DEFAULT
	releaseall
	end

DebugScript_DaycareMonsNotCompatible::
	msgbox DebugText_DaycarePokemonNotCompatible, MSGBOX_DEFAULT
	releaseall
	end

DebugText_DaycareNoPokemon:
	.string "You have no Pokémon at Daycare.$"

DebugText_DaycareOnePokemon:
	.string "You have only one Pokémon at Daycare.$"

DebugText_DaycarePokemonNotCompatible:
	.string "Your Pokémon at Daycare can't\nhave babies together!$"

Debug_ShowExpansionVersion::
	callnative BufferExpansionVersion
	msgbox Debug_ExpansionVersion, MSGBOX_DEFAULT
	release
	end

Debug_ExpansionVersion:
	.string "pokeemerald-expansion {STR_VAR_1}$"

Debug_Follower_NPC_Not_Enabled::
	msgbox Debug_Enable_To_Use_Follower_NPCs, MSGBOX_DEFAULT
	release
	end

Debug_Enable_To_Use_Follower_NPCs:
	.string "Feature unavailable.\nSet FNPC_ENABLE_NPC_FOLLOWERS to\lTRUE in 'include/config/follower_npc.h'.$"

Debug_Follower_NPC_Event_Script::
	lock
	facefollowernpc
	msgbox Debug_Follower_NPC_Test_Message, MSGBOX_DEFAULT
	releaseall
	end

Debug_Follower_NPC_Test_Message:
	.string "This is a Follower NPC test.$"

Debug_EventScript_Mining_Minigame::
	fadescreen FADE_TO_BLACK
	special StartMining
	release
	end

Debug_EventScript_Steven_Multi::
	call MossdeepCity_SpaceCenter_2F_EventScript_ChoosePartyForMultiBattle
	release
	end

Debug_EventScript_WallyTutorial::
	special SavePlayerParty
	special LoadWallyZigzagoon
	special StartWallyTutorialBattle
	special LoadPlayerParty
	release
	end

Debug_BerryPestsDisabled::
	msgbox DebugText_BerryPestsDisabled, MSGBOX_DEFAULT
	release
	end

DebugText_BerryPestsDisabled:
	.string "OW_BERRY_PESTS is disabled.\n"
	.string "Unable to force pests onto berry trees.$"

Debug_BerryWeedsDisabled::
	msgbox DebugText_BerryWeedsDisabled, MSGBOX_DEFAULT
	release
	end

DebugText_BerryWeedsDisabled:
	.string "OW_BERRY_WEEDS is disabled.\n"
	.string "Unable to force weeds onto berry trees.$"

Debug_EventScript_InflictStatus1::
	lockall
	getpartysize
	goto_if_eq VAR_RESULT, 0, Debug_NoPokemon
	dynmultipush Debug_EventScript_InflictStatus1_Text_Single, 0
	dynmultipush Debug_EventScript_InflictStatus1_Text_PartyWide, 1
	dynmultipush Debug_EventScript_InflictStatus1_Text_Close, 2
	dynmultistack 0, 0, FALSE, 3 FALSE, 0, NULL
	switch VAR_RESULT
	case 0, Debug_EventScript_InflictStatus1_Single
	case 1, Debug_EventScript_InflictStatus1_Party
	case 2, Debug_EventScript_InflictStatus1_Close
Debug_EventScript_InflictStatus1_Close:
	releaseall
	end

Debug_EventScript_InflictStatus1_Single:
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Debug_EventScript_InflictStatus1_Close
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, Debug_EventScript_InflictStatus1_Close
	dynmultipush Debug_EventScript_InflictStatus1_Text_Poison, 0
	dynmultipush Debug_EventScript_InflictStatus1_Text_Paralysis, 1
	dynmultipush Debug_EventScript_InflictStatus1_Text_Sleep, 2
	dynmultipush Debug_EventScript_InflictStatus1_Text_Burn, 3
	dynmultipush Debug_EventScript_InflictStatus1_Text_Freeze, 4
	dynmultipush Debug_EventScript_InflictStatus1_Text_Frostbite, 5
	dynmultipush Debug_EventScript_InflictStatus1_Text_Close, 6
	dynmultistack 0, 0, FALSE, 7, FALSE, 0, NULL
	switch VAR_RESULT
	case 0, Debug_EventScript_InflictStatus1_Single_Poison
	case 1, Debug_EventScript_InflictStatus1_Single_Paralysis
	case 2, Debug_EventScript_InflictStatus1_Single_Sleep
	case 3, Debug_EventScript_InflictStatus1_Single_Burn
	case 4, Debug_EventScript_InflictStatus1_Single_Freeze
	case 5, Debug_EventScript_InflictStatus1_Single_Frostbite
	case 6, Debug_EventScript_InflictStatus1_Close
	case MULTI_B_PRESSED, Debug_EventScript_InflictStatus1_Close
	releaseall
	end

Debug_EventScript_KoPokemon::
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Debug_EventScript_InflictStatus1_Close
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, Debug_EventScript_InflictStatus1_Close
	setko VAR_0x8004
	releaseall
	end

Debug_EventScript_SetHiddenNature::
	special ChoosePartyMon
	goto_if_ge VAR_0x8004, PARTY_SIZE, Debug_EventScript_InflictStatus1_Close
	specialvar VAR_RESULT, ScriptGetPartyMonSpecies
	goto_if_eq VAR_RESULT, SPECIES_EGG, Debug_EventScript_InflictStatus1_Close
	dynmultipush Debug_EventScript_ChangeNature_Text_Hardy, 0
	dynmultipush Debug_EventScript_ChangeNature_Text_Lonely, 1
	dynmultipush Debug_EventScript_ChangeNature_Text_Brave, 2
	dynmultipush Debug_EventScript_ChangeNature_Text_Adamant, 3
	dynmultipush Debug_EventScript_ChangeNature_Text_Naughty, 4
	dynmultipush Debug_EventScript_ChangeNature_Text_Bold, 5
	dynmultipush Debug_EventScript_ChangeNature_Text_Docile, 6
	dynmultipush Debug_EventScript_ChangeNature_Text_Relaxed, 7
	dynmultipush Debug_EventScript_ChangeNature_Text_Impish, 8
	dynmultipush Debug_EventScript_ChangeNature_Text_Lax, 9
	dynmultipush Debug_EventScript_ChangeNature_Text_Timid, 10
	dynmultipush Debug_EventScript_ChangeNature_Text_Hasty, 11
	dynmultipush Debug_EventScript_ChangeNature_Text_Serious, 12
	dynmultipush Debug_EventScript_ChangeNature_Text_Jolly, 13
	dynmultipush Debug_EventScript_ChangeNature_Text_Naive, 14
	dynmultipush Debug_EventScript_ChangeNature_Text_Modest, 15
	dynmultipush Debug_EventScript_ChangeNature_Text_Mild, 16
	dynmultipush Debug_EventScript_ChangeNature_Text_Quiet, 17
	dynmultipush Debug_EventScript_ChangeNature_Text_Bashful, 18
	dynmultipush Debug_EventScript_ChangeNature_Text_Rash, 19
	dynmultipush Debug_EventScript_ChangeNature_Text_Calm, 20
	dynmultipush Debug_EventScript_ChangeNature_Text_Gentle, 21
	dynmultipush Debug_EventScript_ChangeNature_Text_Sassy, 22
	dynmultipush Debug_EventScript_ChangeNature_Text_Careful, 23
	dynmultipush Debug_EventScript_ChangeNature_Text_Quirky, 24
	dynmultistack 0, 0, TRUE, 7, FALSE, 0, NULL
	switch VAR_RESULT
	case MULTI_B_PRESSED, Debug_EventScript_InflictStatus1_Close
	special SetHiddenNature
	releaseall
	end

Debug_EventScript_SetAbility::
	special ChoosePartyMon
	callnative DebugNative_GetAbilityNames
	dynmultipush gStringVar1, 0
	dynmultipush gStringVar2, 1
	dynmultipush gStringVar3, 2
	dynmultistack 0, 0, FALSE, 3 FALSE, 0, NULL
	switch VAR_RESULT
	case MULTI_B_PRESSED, Debug_EventScript_SetAbilityClose
	special SetAbility
Debug_EventScript_SetAbilityClose:
	releaseall
	end

Debug_EventScript_SetFriendship::
	special ChoosePartyMon
	callnative DebugNative_Party_SetFriendship
	releaseall
	end

Debug_EventScript_GivePokerus::
	special ChoosePartyMon
	callnative DebugNative_Party_SetPokerus
	releaseall
	end

Debug_EventScript_InflictStatus1_Single_Poison:
	setstatus1 STATUS1_POISON, VAR_0x8004
	releaseall
	end

Debug_EventScript_InflictStatus1_Single_Paralysis:
	setstatus1 STATUS1_PARALYSIS, VAR_0x8004
	releaseall
	end

Debug_EventScript_InflictStatus1_Single_Sleep:
	setstatus1 STATUS1_SLEEP, VAR_0x8004
	releaseall
	end

Debug_EventScript_InflictStatus1_Single_Burn:
	setstatus1 STATUS1_BURN, VAR_0x8004
	releaseall
	end

Debug_EventScript_InflictStatus1_Single_Freeze:
	setstatus1 STATUS1_FREEZE, VAR_0x8004
	releaseall
	end

Debug_EventScript_InflictStatus1_Single_Frostbite:
	setstatus1 STATUS1_FROSTBITE, VAR_0x8004
	releaseall
	end

Debug_EventScript_InflictStatus1_Party:
	dynmultipush Debug_EventScript_InflictStatus1_Text_Poison, 0
	dynmultipush Debug_EventScript_InflictStatus1_Text_Paralysis, 1
	dynmultipush Debug_EventScript_InflictStatus1_Text_Sleep, 2
	dynmultipush Debug_EventScript_InflictStatus1_Text_Burn, 3
	dynmultipush Debug_EventScript_InflictStatus1_Text_Freeze, 4
	dynmultipush Debug_EventScript_InflictStatus1_Text_Frostbite, 5
	dynmultipush Debug_EventScript_InflictStatus1_Text_Close, 6
	dynmultistack 0, 0, FALSE, 7, FALSE, 0, NULL
	switch VAR_RESULT
	case 0, Debug_EventScript_InflictStatus1_Party_Poison
	case 1, Debug_EventScript_InflictStatus1_Party_Paralysis
	case 2, Debug_EventScript_InflictStatus1_Party_Sleep
	case 3, Debug_EventScript_InflictStatus1_Party_Burn
	case 4, Debug_EventScript_InflictStatus1_Party_Freeze
	case 5, Debug_EventScript_InflictStatus1_Party_Frostbite
	case 6, Debug_EventScript_InflictStatus1_Close
	case MULTI_B_PRESSED, Debug_EventScript_InflictStatus1_Close
	releaseall
	end

Debug_EventScript_InflictStatus1_Party_Poison:
	setstatus1 STATUS1_POISON, PARTY_SIZE
	releaseall
	end

Debug_EventScript_InflictStatus1_Party_Paralysis:
	setstatus1 STATUS1_PARALYSIS, PARTY_SIZE
	releaseall
	end

Debug_EventScript_InflictStatus1_Party_Sleep:
	setstatus1 STATUS1_SLEEP, PARTY_SIZE
	releaseall
	end

Debug_EventScript_InflictStatus1_Party_Burn:
	setstatus1 STATUS1_BURN, PARTY_SIZE
	releaseall
	end

Debug_EventScript_InflictStatus1_Party_Freeze:
	setstatus1 STATUS1_FREEZE, PARTY_SIZE
	releaseall
	end

Debug_EventScript_InflictStatus1_Party_Frostbite:
	setstatus1 STATUS1_FROSTBITE, PARTY_SIZE
	releaseall
	end

Debug_EventScript_InflictStatus1_Text_Single:
	.string "Single$"

Debug_EventScript_InflictStatus1_Text_PartyWide:
	.string "Party-wide$"

Debug_EventScript_InflictStatus1_Text_Close:
	.string "Close$"

Debug_EventScript_InflictStatus1_Text_Poison:
	.string "Poison$"

Debug_EventScript_InflictStatus1_Text_Paralysis:
	.string "Paralysis$"

Debug_EventScript_InflictStatus1_Text_Sleep:
	.string "Sleep$"

Debug_EventScript_InflictStatus1_Text_Burn:
	.string "Burn$"

Debug_EventScript_InflictStatus1_Text_Freeze:
	.string "Freeze$"

Debug_EventScript_InflictStatus1_Text_Frostbite:
	.string "Frostbite$"

Debug_EventScript_InflictStatus1_Text_KO:
	.string "KO$"

Debug_EventScript_ChangeNature_Text_Hardy:
	.string "Hardy$"
Debug_EventScript_ChangeNature_Text_Lonely:
	.string "Lonely$"
Debug_EventScript_ChangeNature_Text_Brave:
	.string "Brave$"
Debug_EventScript_ChangeNature_Text_Adamant:
	.string "Adamant$"
Debug_EventScript_ChangeNature_Text_Naughty:
	.string "Naughty$"
Debug_EventScript_ChangeNature_Text_Bold:
	.string "Bold$"
Debug_EventScript_ChangeNature_Text_Docile:
	.string "Docile$"
Debug_EventScript_ChangeNature_Text_Relaxed:
	.string "Relaxed$"
Debug_EventScript_ChangeNature_Text_Impish:
	.string "Impish$"
Debug_EventScript_ChangeNature_Text_Lax:
	.string "Lax$"
Debug_EventScript_ChangeNature_Text_Timid:
	.string "Timid$"
Debug_EventScript_ChangeNature_Text_Hasty:
	.string "Hasty$"
Debug_EventScript_ChangeNature_Text_Serious:
	.string "Serious$"
Debug_EventScript_ChangeNature_Text_Jolly:
	.string "Jolly$"
Debug_EventScript_ChangeNature_Text_Naive:
	.string "Naive$"
Debug_EventScript_ChangeNature_Text_Modest:
	.string "Modest$"
Debug_EventScript_ChangeNature_Text_Mild:
	.string "Mild$"
Debug_EventScript_ChangeNature_Text_Quiet:
	.string "Quiet$"
Debug_EventScript_ChangeNature_Text_Bashful:
	.string "Bashful$"
Debug_EventScript_ChangeNature_Text_Rash:
	.string "Rash$"
Debug_EventScript_ChangeNature_Text_Calm:
	.string "Calm$"
Debug_EventScript_ChangeNature_Text_Gentle:
	.string "Gentle$"
Debug_EventScript_ChangeNature_Text_Sassy:
	.string "Sassy$"
Debug_EventScript_ChangeNature_Text_Careful:
	.string "Careful$"
Debug_EventScript_ChangeNature_Text_Quirky:
	.string "Quirky$"

Debug_EventScript_EWRAMCounters::
	callnative CheckEWRAMCounters
	msgbox Debug_EventScript_EWRAMCounters_Text, MSGBOX_DEFAULT
	release
	end

Debug_EventScript_EWRAMCounters_Text::
	.string "Follower Steps: {STR_VAR_1}.\n"
	.string "Fishing Chain: {STR_VAR_2}.$"

Debug_EventScript_FontTest_Text_1::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Angel Adept Blind Bodice Clique\n"
	.string "Coast Dunce Docile Enact Eosin\l"
	.string "Furlong Focal Gnome Gondola Human\l"
	.string "Hoist Inlet Iodine Justin Jocose\l"
	.string "Knoll Koala Linden Loads Milliner\l"
	.string "Modal Number Nodule Onset Oddball\l"
	.string "Pneumo Poncho Quanta Qophs Rhone\l"
	.string "Roman Snout Sodium Tundra Tocsin\l"
	.string "Uncle Udder Vulcan Vocal Whale\l"
	.string "Woman Xmas Xenon Yunnan Young\l"
	.string "Zloty Zodiac.$"

Debug_EventScript_FontTest_Text_2::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Angel angel adept for the nuance loads\n"
	.string "of the arena cocoa and quaalude. Blind\l"
	.string "blind bodice for the submit oboe of the\l"
	.string "club snob and abbot. Clique clique\l"
	.string "coast for the pouch loco of the franc\l"
	.string "assoc and accede. Dunce dunce docile\l"
	.string "for the loudness mastodon of the\l"
	.string "loud statehood and huddle.$"

Debug_EventScript_FontTest_Text_3::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Enact enact eosin for the quench coed\n"
	.string "of the pique canoe and bleep. Furlong\l"
	.string "furlong focal for the genuflect\l"
	.string "profound of the motif aloof and offers.\l"
	.string "Gnome gnome gondola for the impugn\l"
	.string "logos of the unplug analog and smuggle.\l"
	.string "Human human hoist for the buddhist\l"
	.string "alcohol of the riyadh caliph and\l"
	.string "bathhouse.$"

Debug_EventScript_FontTest_Text_4::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Inlet inlet iodine for the quince\n"
	.string "champion of the ennui scampi and shiite.\l"
	.string "Justin justin jocose for the djibouti\l"
	.string "sojourn of the oranj raj and hajjis.\l"
	.string "Knoll knoll koala for the banknote\l"
	.string "lookout of the dybbuk outlook and\l"
	.string "trekked. Linden linden loads for the\l"
	.string "ulna monolog of the consul menthol and\l"
	.string "shallot.$"

Debug_EventScript_FontTest_Text_5::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Milliner milliner modal for the alumna\n"
	.string "solomon of the album custom and summon.\l"
	.string "Number number nodule for the unmade\l"
	.string "economic of the shotgun bison and\l"
	.string "tunnel. Onset onset oddball for the\l"
	.string "abandon podium of the antiquo tempo\l"
	.string "and moonlit. Pneumo pneumo poncho for\l"
	.string "the dauphin opossum of the holdup\l"
	.string "bishop and supplies.$"

Debug_EventScript_FontTest_Text_6::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Quanta quanta qophs for the inquest\n"
	.string "sheqel of the cinq coq and suqqu. Rhone\l"
	.string "rhone roman for the burnt porous of the\l"
	.string "lemur clamor and carrot. Snout snout\l"
	.string "sodium for the ensnare bosom of the\l"
	.string "genus pathos and missing. Tundra\l"
	.string "tundra tocsin for the nutmeg isotope\l"
	.string "of the peasant ingot and ottoman.$"

Debug_EventScript_FontTest_Text_7::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Uncle uncle udder for the dunes cloud\n"
	.string "of the hindu thou and continuum. Vulcan\l"
	.string "vulcan vocal for the alluvial ovoid of\l"
	.string "the yugoslav chekhov and revved. Whale\l"
	.string "whale woman for the meanwhile blowout\l"
	.string "of the forepaw meadow and glowworm.\l"
	.string "Xmas xmas xenon for the bauxite\l"
	.string "doxology of the tableaux equinox and\l"
	.string "exxon.$"

Debug_EventScript_FontTest_Text_8::
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "Yunnan yunnan young for the dynamo\n"
	.string "coyote of the obloquy employ and\l"
	.string "sayyid. Zloty zloty zodiac for the gizmo\l"
	.string "ozone of the franz laissez and buzzing.$"


Debug_EventScript_FontTest_Text_9::                 @ Special thanks to Nintendo for this nice pangram to test other glyphs
	.string "{FONT_SMALL_NARROWER}"                 @ Edit this to test your font
	.string "42 × 138 = 5796.\n"
	.string "Mr Jock, TV quiz PhD: bags 20% fewer\l"
	.string "lynx at a café; voilà, they're “worth”\l"
	.string "♂1/♀1 = ¥1. That's 10 + 9 - 8 = 11\l"
	.string "Nintendo GBA can connect to a Nintendo\l"
	.string "GameCube console! He claimed-though I don't\l"
	.string "believe him-to have done so in an eyes-shut\l"
	.string "state…?$"

Debug_PrintFontTest::
	msgbox Debug_EventScript_FontTest_Text_1, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_2, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_3, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_4, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_5, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_6, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_7, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_8, MSGBOX_DEFAULT
	msgbox Debug_EventScript_FontTest_Text_9, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_FontTest::
	lockall
	goto Debug_PrintFontTest
@	goto_if_eq VAR_RESULT, 0, Debug_NoPokemon
@	dynmultipush Debug_EventScript_InflictStatus1_Text_Single, 0
@	dynmultipush Debug_EventScript_InflictStatus1_Text_PartyWide, 1
@	dynmultipush Debug_EventScript_InflictStatus1_Text_Close, 2
@	dynmultistack 0, 0, FALSE, 3 FALSE, 0, NULL
@	switch VAR_RESULT
@	case 0, Debug_EventScript_InflictStatus1_Single
@	case 1, Debug_EventScript_InflictStatus1_Party
@	case 2, Debug_EventScript_InflictStatus1_Close
@Debug_EventScript_InflictStatus1_Close:
@	releaseall
@	end

Debug_EventScript_TellTheTime::
	callnative DebugMenu_CalculateTime
	msgbox Debug_EventScript_TellTheTime_Text_0, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_PrintTimeOfDay::
	callnative DebugMenu_CalculateTimeOfDay
	msgbox DebugEventScript_PrintWeekday_Text_0, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_FakeRTCNotEnabled::
	msgbox Debug_EventScript_FakeRTCNotEnabled_Text_0, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_FakeRTCNotEnabled_Text_0:
	.string "You currently do not have Fake RTC\nenabled. Please enable it in include/\lconfig/overworld.h$"


@ Designated evil-org double battle test: TRAINER_GRUNT_RUSTURF_TUNNEL is the
@ designated row in src/data/story_encounters.h, and it is placed in the second
@ opponent slot so the opponent-B lookup and the partner scaling are both exercised.
@ There is no partner in this battle; that is what the assisted entry is for. The
@ encounter is reset and the trainer flag check is skipped, so the debug entry can be
@ replayed after both grunts are defeated.
Debug_EventScript_StoryDoubleEncounter::
	setvar VAR_0x8004, EVIL_ENCOUNTER_RUSTURF_TUNNEL
	special StorySys_Debug_ResetEncounter
	setvar VAR_0x8004, TRAINER_GRUNT_RUSTURF_TUNNEL
	special StorySys_BeginEncounter
	trainerbattle LOCALID_NONE, TRAINER_GRUNT_AQUA_HIDEOUT_1, PetalburgWoods_Text_NoOneCrossesTeamAqua, PetalburgWoods_Text_YoureKiddingMe, NULL, LOCALID_NONE, TRAINER_GRUNT_RUSTURF_TUNNEL, PetalburgWoods_Text_NoOneCrossesTeamAqua, PetalburgWoods_Text_YoureKiddingMe, NULL, NULL, Route104_Text_GinaNotEnoughMons, TRUE, TRUE, TRUE, FALSE, FALSE, TRUE, FALSE, TRUE
	special StorySys_EndEncounter
	releaseall
	end

@ Designated assisted battle test: the rival joins as the AI partner against the
@ Petalburg Woods grunt, so EVIL_OUTCOME_ASSISTED can be reached from the debug menu.
@ The encounter is reset first, because a completed encounter refuses to start again.
@ The rival friendship is set to 60 here on purpose: the rival-help check needs the
@ friendly band, and the debug entry must work on any save.
Debug_EventScript_StoryAssistedBattle::
	setvar VAR_0x8004, EVIL_ENCOUNTER_PETALBURG_WOODS
	special StorySys_Debug_ResetEncounter
	setvar VAR_0x8004, STORY_CHAR_RIVAL
	setvar VAR_0x8005, 60
	special StorySys_Debug_SetFriendship
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_BeginEncounter
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	special StorySys_EnableRivalHelp
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_StoryAssistedUnavailable
	multi_2_vs_1 TRAINER_GRUNT_PETALBURG_WOODS, PetalburgWoods_Text_YoureKiddingMe, PARTNER_RIVAL
	goto_if_ne VAR_RESULT, 1, Debug_EventScript_StoryAssistedLost
	setvar VAR_0x8004, EVIL_OUTCOME_ASSISTED
	special StorySys_CompleteEncounter
	msgbox Debug_EventScript_StoryAssistedWinText, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_StoryAssistedLost::
	special StorySys_EncounterLost
	msgbox Debug_EventScript_StoryAssistedLostText, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_StoryAssistedUnavailable::
	msgbox Debug_EventScript_StoryAssistedUnavailableText, MSGBOX_DEFAULT
	releaseall
	end

@ Makes the Petalburg Woods rival scene replayable on a used save: resets encounter 1,
@ the grunt's trainer flag, the map trigger var and the two object hide flags. Debug only;
@ it does not change friendship or Renown.
Debug_EventScript_StoryResetPetalburg::
	setvar VAR_0x8004, EVIL_ENCOUNTER_PETALBURG_WOODS
	special StorySys_Debug_ResetEncounter
	setvar VAR_0x8004, TRAINER_GRUNT_PETALBURG_WOODS
	cleartrainerflag VAR_0x8004
	setvar VAR_PETALBURG_WOODS_STATE, 0
	clearflag FLAG_HIDE_PETALBURG_WOODS_AQUA_GRUNT
	clearflag FLAG_HIDE_PETALBURG_WOODS_DEVON_EMPLOYEE
	msgbox Debug_EventScript_StoryResetPetalburg_Text, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_StoryResetCinematic::
	call LittlerootTown_EventScript_ResetCinematicPrototype
	msgbox Debug_EventScript_StoryResetCinematic_Text, MSGBOX_DEFAULT
	releaseall
	end

@ Infernape Story 1 test helpers. Reset the story flags/vars, the Rillaboom
@ trainer flag and the relic, and hide the cutscene actors again.
Debug_EventScript_StoryResetInfernapeState::
	clearflag FLAG_INFERNAPE_STORY_DONE
	clearflag FLAG_INFERNAPE_RELIC_KEPT_BY_NPC
	clearflag FLAG_INFERNAPE_STORY_WARDEN_MET
	setvar VAR_INFERNAPE_STORY_STATE, 0
	setvar VAR_TEMP_0, 0
	setflag FLAG_HIDE_ANCIENT_FOREST_BLUE
	setflag FLAG_HIDE_ANCIENT_FOREST_THIRD
	setflag FLAG_HIDE_ANCIENT_FOREST_OWNER_MON
	setflag FLAG_HIDE_ANCIENT_FOREST_RILLABOOM
	setflag FLAG_HIDE_ANCIENT_FOREST_INFERNAPE
	setvar VAR_0x8004, TRAINER_RILLABOOM
	cleartrainerflag VAR_0x8004
	checkitem ITEM_INFERNAPE_RELIC, 1
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_StoryResetInfernapeStateDone
	removeitem ITEM_INFERNAPE_RELIC, 1
Debug_EventScript_StoryResetInfernapeStateDone:
	return

Debug_EventScript_StoryResetInfernape::
	call Debug_EventScript_StoryResetInfernapeState
	msgbox Debug_EventScript_StoryResetInfernape_Text, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_StoryInfernapeTurtwig::
	setflag FLAG_SYSTEM_NEW_SINNOH
	setvar VAR_STARTER_MON, 0
	call Debug_EventScript_StoryResetInfernapeState
	setflag FLAG_BADGE06_GET
	special InfernapeStory_ClearPlayerPartySpecial
	givemon SPECIES_TORTERRA, 50, ITEM_NONE, move1 = MOVE_WOOD_HAMMER, move2 = MOVE_EARTHQUAKE, move3 = MOVE_STONE_EDGE, move4 = MOVE_CRUNCH
	givemon SPECIES_STARAPTOR, 45, ITEM_NONE, move1 = MOVE_BRAVE_BIRD, move2 = MOVE_RETURN, move3 = MOVE_CLOSE_COMBAT, move4 = MOVE_U_TURN
	givemon SPECIES_FLOATZEL, 45, ITEM_NONE, move1 = MOVE_WATERFALL, move2 = MOVE_CRUNCH, move3 = MOVE_ICE_PUNCH, move4 = MOVE_AQUA_JET
	special HealPlayerParty
	msgbox Debug_EventScript_StoryInfernapeTurtwig_Text, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_ROUTE121, 20, 7
	waitstate
	releaseall
	end

Debug_EventScript_StoryInfernapeChimchar::
	setflag FLAG_SYSTEM_NEW_SINNOH
	setvar VAR_STARTER_MON, 1
	call Debug_EventScript_StoryResetInfernapeState
	setflag FLAG_BADGE06_GET
	special InfernapeStory_ClearPlayerPartySpecial
	givemon SPECIES_INFERNAPE, 50, ITEM_NONE, move1 = MOVE_FLARE_BLITZ, move2 = MOVE_CLOSE_COMBAT, move3 = MOVE_THUNDER_PUNCH, move4 = MOVE_U_TURN
	givemon SPECIES_STARAPTOR, 45, ITEM_NONE, move1 = MOVE_BRAVE_BIRD, move2 = MOVE_RETURN, move3 = MOVE_CLOSE_COMBAT, move4 = MOVE_U_TURN
	givemon SPECIES_FLOATZEL, 45, ITEM_NONE, move1 = MOVE_WATERFALL, move2 = MOVE_CRUNCH, move3 = MOVE_ICE_PUNCH, move4 = MOVE_AQUA_JET
	special HealPlayerParty
	msgbox Debug_EventScript_StoryInfernapeChimchar_Text, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_ROUTE121, 20, 7
	waitstate
	releaseall
	end

Debug_EventScript_StoryInfernapePiplup::
	setflag FLAG_SYSTEM_NEW_SINNOH
	setvar VAR_STARTER_MON, 2
	call Debug_EventScript_StoryResetInfernapeState
	setflag FLAG_BADGE06_GET
	special InfernapeStory_ClearPlayerPartySpecial
	givemon SPECIES_EMPOLEON, 50, ITEM_NONE, move1 = MOVE_HYDRO_PUMP, move2 = MOVE_FLASH_CANNON, move3 = MOVE_ICE_BEAM, move4 = MOVE_DRILL_PECK
	givemon SPECIES_STARAPTOR, 45, ITEM_NONE, move1 = MOVE_BRAVE_BIRD, move2 = MOVE_RETURN, move3 = MOVE_CLOSE_COMBAT, move4 = MOVE_U_TURN
	givemon SPECIES_FLOATZEL, 45, ITEM_NONE, move1 = MOVE_WATERFALL, move2 = MOVE_CRUNCH, move3 = MOVE_ICE_PUNCH, move4 = MOVE_AQUA_JET
	special HealPlayerParty
	msgbox Debug_EventScript_StoryInfernapePiplup_Text, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_ROUTE121, 20, 7
	waitstate
	releaseall
	end

Debug_EventScript_StoryInfernapeNoBadge::
	setflag FLAG_SYSTEM_NEW_SINNOH
	setvar VAR_STARTER_MON, 1
	call Debug_EventScript_StoryResetInfernapeState
	clearflag FLAG_BADGE06_GET
	special InfernapeStory_ClearPlayerPartySpecial
	givemon SPECIES_INFERNAPE, 50, ITEM_NONE, move1 = MOVE_FLARE_BLITZ, move2 = MOVE_CLOSE_COMBAT, move3 = MOVE_THUNDER_PUNCH, move4 = MOVE_U_TURN
	special HealPlayerParty
	msgbox Debug_EventScript_StoryInfernapeNoBadge_Text, MSGBOX_DEFAULT
	closemessage
	fadescreen FADE_TO_BLACK
	warp MAP_ROUTE121, 20, 7
	waitstate
	releaseall
	end

@ Story-system test helpers. Friendship is save data, not a flag or var, so the debug
@ menu sets the rival's value directly; the Petalburg Woods scene reads it at battle time.
Debug_EventScript_StoryRivalFriendship60::
	setvar VAR_0x8004, STORY_CHAR_RIVAL
	setvar VAR_0x8005, 60
	special StorySys_Debug_SetFriendship
	msgbox Debug_EventScript_StoryFriendship60_Text, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_StoryRivalFriendship50::
	setvar VAR_0x8004, STORY_CHAR_RIVAL
	setvar VAR_0x8005, 50
	special StorySys_Debug_SetFriendship
	msgbox Debug_EventScript_StoryFriendship50_Text, MSGBOX_DEFAULT
	releaseall
	end

@ Prints the story save state: friendship, Renown, both encounter states and the
@ pending enemy snapshot. Use it before and after saving to verify persistence.
@ One msgbox per string variable, because a msgbox shows only two lines.
Debug_EventScript_StoryShowState::
	callnative DebugNative_StoryShowState
	msgbox Debug_EventScript_StoryShowState_Text_Friendship, MSGBOX_DEFAULT
	msgbox Debug_EventScript_StoryShowState_Text_Encounters, MSGBOX_DEFAULT
	msgbox Debug_EventScript_StoryShowState_Text_Snapshot, MSGBOX_DEFAULT
	releaseall
	end

@ Temporary test helper for the special encounter system. Force a species from the Debug
@ menu (Story Systems > Force special encounter), then walk in grass or water: the next
@ suitable wild encounter is that species. Use this screen before and after the battle to
@ check the class, the level rule, capture prevention, the one-time reward and the
@ discovered/defeated state.
Debug_EventScript_SpecialEncounterState::
	callnative DebugNative_SpecialEncounterState
	msgbox Debug_EventScript_SpecialEncounterState_Text_Species, MSGBOX_DEFAULT
	msgbox Debug_EventScript_SpecialEncounterState_Text_Level, MSGBOX_DEFAULT
	msgbox Debug_EventScript_SpecialEncounterState_Text_Discovery, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_SpecialEncounterState_Text_Species:
	.string "{STR_VAR_1}$"

Debug_EventScript_SpecialEncounterState_Text_Level:
	.string "{STR_VAR_2}$"

Debug_EventScript_SpecialEncounterState_Text_Discovery:
	.string "{STR_VAR_3}$"

Debug_EventScript_StoryResetPetalburg_Text:
	.string "Petalburg Woods encounter reset.\nSet the rival's friendship, then walk\linto the woods to replay the scene.$"

Debug_EventScript_StoryResetCinematic_Text:
	.string "Cinematic prototype flag reset.\nTalk to the Researcher in Littleroot\lTown to replay the sequence.$"

Debug_EventScript_StoryResetInfernape_Text:
	.string "Infernape story reset.\n"
	.string "Flags, warden flag, state var and\l"
	.string "the relic are clear.$"

Debug_EventScript_StoryInfernapeTurtwig_Text:
	.string "Turtwig save: BLUE owns INFERNAPE.\n"
	.string "Party: TORTERRA and allies.\p"
	.string "Talk to the warden at the forest\n"
	.string "gateway. BLUE's INFERNAPE wins in a\l"
	.string "short overworld scene.$"

Debug_EventScript_StoryInfernapeChimchar_Text:
	.string "Chimchar save: PLAYER owns INFERNAPE.\n"
	.string "Party: INFERNAPE plus two allies.\p"
	.string "Talk to the warden. Only INFERNAPE\n"
	.string "may fight RILLABOOM.\p"
	.string "Player > Toggle gender tests RED\n"
	.string "and LEAF as the player.$"

Debug_EventScript_StoryInfernapePiplup_Text:
	.string "Piplup save: third trainer owns\n"
	.string "INFERNAPE.\p"
	.string "RED player: LEAF owns INFERNAPE.\n"
	.string "LEAF player: RED owns INFERNAPE.\p"
	.string "Use Player > Toggle gender to test\n"
	.string "both. Talk to the warden.$"

Debug_EventScript_StoryInfernapeNoBadge_Text:
	.string "No 6th BADGE test setup.\n"
	.string "Party: INFERNAPE.\p"
	.string "Talk to the warden: entry must be\n"
	.string "refused.$"

Debug_EventScript_StoryFriendship60_Text:
	.string "Rival friendship set to 60.\nThe rival-help path is armed.$"

Debug_EventScript_StoryFriendship50_Text:
	.string "Rival friendship set to 50.\nThe rival-help path is disarmed.$"

Debug_EventScript_StoryAssistedWinText:
	.string "Assisted battle won.\nRenown was paid for the win.$"

Debug_EventScript_StoryAssistedLostText:
	.string "Assisted battle lost.\nThe encounter can be retried.$"

Debug_EventScript_StoryAssistedUnavailableText:
	.string "The rival is not friendly enough\nto join this battle.$"

Debug_EventScript_StoryShowState_Text_Friendship:
	.string "{STR_VAR_1}$"

Debug_EventScript_StoryShowState_Text_Encounters:
	.string "{STR_VAR_2}$"

Debug_EventScript_StoryShowState_Text_Snapshot:
	.string "{STR_VAR_3}$"

Debug_EventScript_TellTheTime_Text_0:
	.string "Time and date:\n"
	.string "{STR_VAR_1}, {STR_VAR_2}:{STR_VAR_3}$"

DebugEventScript_PrintWeekday_Text_0:
	.string "Time of day: {STR_VAR_1}$"

Debug_EventScript_MegaStoneBlockerTest::
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_RESCUED_BIRCH
	setflag FLAG_ADVENTURE_STARTED
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	setflag FLAG_BADGE01_GET
	givemon SPECIES_AGGRON, 30, ITEM_NONE, move1=MOVE_CUT
	givemon SPECIES_PIDGEOT, 30, ITEM_NONE
	callnative MegaStone_DebugSetupBlockerTest
	msgbox Debug_EventScript_MegaStoneBlockerTest_Text, MSGBOX_DEFAULT
	warp MAP_ROUTE116, 20, 6
	release
	end

Debug_EventScript_MegaStoneBlockerTestNoCut::
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_RESCUED_BIRCH
	setflag FLAG_ADVENTURE_STARTED
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	clearflag FLAG_BADGE01_GET
	givemon SPECIES_AGGRON, 30, ITEM_NONE
	givemon SPECIES_PIDGEOT, 30, ITEM_NONE
	callnative MegaStone_DebugSetupBlockerTest
	msgbox Debug_EventScript_MegaStoneBlockerTestNoCut_Text, MSGBOX_DEFAULT
	warp MAP_ROUTE116, 20, 6
	release
	end

Debug_EventScript_MegaStoneBlockerTest_Text:
	.string "Aggronite placed on Route 116.\nPidgeotite placed in Petalburg Woods.$"

Debug_EventScript_MegaStoneBlockerTestNoCut_Text:
	.string "Aggronite placed on Route 116.\nPidgeotite placed in Petalburg Woods.\nNo Cut capability: blocker should fail.$"

Debug_EventScript_MegaStonePetalburgTest::
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_RESCUED_BIRCH
	setflag FLAG_ADVENTURE_STARTED
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	setflag FLAG_BADGE01_GET
	callnative MegaStone_DebugSetupPetalburgTest
	warp MAP_PETALBURG_WOODS, 18, 10
	waitstate
	release
	end

Debug_EventScript_MegaStonePetalburgNoCutTest::
	setflag FLAG_SYS_POKEMON_GET
	setflag FLAG_RESCUED_BIRCH
	setflag FLAG_ADVENTURE_STARTED
	setflag FLAG_SYS_POKEDEX_GET
	special SetUnlockedPokedexFlags
	setflag FLAG_SYS_NATIONAL_DEX
	special EnableNationalPokedex
	setflag FLAG_RECEIVED_RUNNING_SHOES
	setflag FLAG_SYS_B_DASH
	clearflag FLAG_BADGE01_GET
	callnative MegaStone_DebugSetupPetalburgNoCutTest
	warp MAP_PETALBURG_WOODS, 18, 10
	waitstate
	release
	end

.if !IS_FRLG
Debug_EventScript_PhaseE_SetupFailed::
	msgbox gStringVar1, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_PhaseE_Leaf_Lab::
	setvar VAR_0x8004, PHASE_E_TEST_LEAF_BIRCHS_LAB
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, 9, 6
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Leaf_Route102::
	setvar VAR_0x8004, PHASE_E_TEST_LEAF_ROUTE102
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_ROUTE102, 20, 12
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Leaf_Rustboro::
	setvar VAR_0x8004, PHASE_E_TEST_LEAF_RUSTBORO
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_RUSTBORO_CITY, 20, 40
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Leaf_Mauville::
	setvar VAR_0x8004, PHASE_E_TEST_LEAF_MAUVILLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_MAUVILLE_CITY, 21, 9
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Leaf_Lilycove::
	setvar VAR_0x8004, PHASE_E_TEST_LEAF_LILYCOVE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Leaf_LilycoveBattle::
	setvar VAR_0x8004, PHASE_E_TEST_LEAF_LILYCOVE_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Red_Lab::
	setvar VAR_0x8004, PHASE_E_TEST_RED_BIRCHS_LAB
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LITTLEROOT_TOWN_PROFESSOR_BIRCHS_LAB, 9, 6
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Red_Route102::
	setvar VAR_0x8004, PHASE_E_TEST_RED_ROUTE102
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_ROUTE102, 20, 12
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Red_Rustboro::
	setvar VAR_0x8004, PHASE_E_TEST_RED_RUSTBORO
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_RUSTBORO_CITY, 20, 40
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Red_Mauville::
	setvar VAR_0x8004, PHASE_E_TEST_RED_MAUVILLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_MAUVILLE_CITY, 21, 9
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Red_Lilycove::
	setvar VAR_0x8004, PHASE_E_TEST_RED_LILYCOVE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_Red_LilycoveBattle::
	setvar VAR_0x8004, PHASE_E_TEST_RED_LILYCOVE_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_MaleTurtwigBattle::
	setvar VAR_0x8004, PHASE_E_TEST_MALE_TURTWIG_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_MaleChimcharBattle::
	setvar VAR_0x8004, PHASE_E_TEST_MALE_CHIMCHAR_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_MalePiplupBattle::
	setvar VAR_0x8004, PHASE_E_TEST_MALE_PIPLUP_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_FemaleTurtwigBattle::
	setvar VAR_0x8004, PHASE_E_TEST_FEMALE_TURTWIG_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_FemaleChimcharBattle::
	setvar VAR_0x8004, PHASE_E_TEST_FEMALE_CHIMCHAR_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_FemalePiplupBattle::
	setvar VAR_0x8004, PHASE_E_TEST_FEMALE_PIPLUP_BATTLE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 17, 35
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_RivalRoute103::
	setvar VAR_0x8004, PHASE_E_TEST_RIVAL_ROUTE103
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_ROUTE103, 10, 4
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_RivalRustboro::
	setvar VAR_0x8004, PHASE_E_TEST_RIVAL_RUSTBORO
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_RUSTBORO_CITY, 16, 54
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_RivalRoute110::
	setvar VAR_0x8004, PHASE_E_TEST_RIVAL_ROUTE110
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_ROUTE110, 34, 57
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_RivalRoute119::
	setvar VAR_0x8004, PHASE_E_TEST_RIVAL_ROUTE119
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_ROUTE119, 25, 30
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_RivalLilycove::
	setvar VAR_0x8004, PHASE_E_TEST_RIVAL_LILYCOVE
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LILYCOVE_CITY, 27, 8
	waitstate
	releaseall
	end

Debug_EventScript_PhaseE_MotherNewSystem::
	setvar VAR_0x8004, PHASE_E_TEST_MOTHER_NEW_SYSTEM
	callnative PhaseETestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	warp MAP_LITTLEROOT_TOWN_MAYS_HOUSE_1F, 2, 8
	waitstate
	releaseall
	end

Debug_EventScript_PhaseG_Report::
	callnative PhaseGTestSuite_ApplyFromScript
	goto_if_eq VAR_RESULT, FALSE, Debug_EventScript_PhaseE_SetupFailed
	msgbox gStringVar1, MSGBOX_DEFAULT
	msgbox gStringVar2, MSGBOX_DEFAULT
	msgbox gStringVar3, MSGBOX_DEFAULT
	msgbox gStringVar4, MSGBOX_DEFAULT
	releaseall
	end

Debug_EventScript_PhaseG_A1::
	setvar VAR_0x8004, PHASE_G_TEST_RELIC_INFERNAPE_MAP
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_A2::
	setvar VAR_0x8004, PHASE_G_TEST_RELIC_TORTERRA_MAP
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_A3::
	setvar VAR_0x8004, PHASE_G_TEST_RELIC_EMPOLEON_MAP
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_A4::
	setvar VAR_0x8004, PHASE_G_TEST_ORDINARY_ITEM_MAP
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_B1::
	setvar VAR_0x8004, PHASE_G_TEST_RELIC_INFERNAPE_OTHER_STARTER
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_B2::
	setvar VAR_0x8004, PHASE_G_TEST_RELIC_TORTERRA_OTHER_STARTER
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_B3::
	setvar VAR_0x8004, PHASE_G_TEST_RELIC_EMPOLEON_OTHER_STARTER
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_C1::
	setvar VAR_0x8004, PHASE_G_TEST_TWO_RELICS
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_C2::
	setvar VAR_0x8004, PHASE_G_TEST_ALL_RELICS
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_D1::
	setvar VAR_0x8004, PHASE_G_TEST_EVOLUTION_INFERNAPE
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_D2::
	setvar VAR_0x8004, PHASE_G_TEST_EVOLUTION_TORTERRA
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_D3::
	setvar VAR_0x8004, PHASE_G_TEST_EVOLUTION_EMPOLEON
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_E1::
	setvar VAR_0x8004, PHASE_G_TEST_NO_RELIC_OTHER_LINE
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_G1::
	setvar VAR_0x8004, PHASE_G_TEST_UNKNOWN_INFERNAPE
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_H1::
	setvar VAR_0x8004, PHASE_G_TEST_HELD_ITEM_ONLY
	goto Debug_EventScript_PhaseG_Report

Debug_EventScript_PhaseG_H2::
	setvar VAR_0x8004, PHASE_G_TEST_PC_ITEM_ONLY
	goto Debug_EventScript_PhaseG_Report
.endif
