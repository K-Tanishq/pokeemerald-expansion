#include <string.h>

#include "global.h"
#include "battle.h"
#include "battle_partner.h"
#include "character_identity.h"
#include "data.h"
#include "event_data.h"
#include "infernape_story.h"
#include "item.h"
#include "pokemon.h"
#include "starter_ownership.h"
#include "test/test.h"
#include "test/overworld_script.h"
#include "script.h"
#include "constants/battle.h"
#include "constants/battle_partner.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/opponents.h"
#include "constants/pokemon.h"
#include "constants/species.h"
#include "constants/trainers.h"
#include "constants/vars.h"

extern const u8 AncientForest_EventScript_CheckAccess[];
extern const u8 AncientForest_EventScript_Opening[];
extern const u8 AncientForest_EventScript_RillaboomConfrontation[];
extern const u8 AncientForest_EventScript_BattleSolo[];
extern const u8 AncientForest_EventScript_NpcVictory[];
extern const u8 AncientForest_EventScript_AfterBattle[];
extern const u8 AncientForest_EventScript_Reconciliation[];
extern const u8 Route121_EventScript_AncientForestWarden[];
extern const u8 Debug_EventScript_StoryInfernapeChimchar[];
extern const u8 Debug_EventScript_StoryResetInfernapeState[];

static void ResetInfernapeTestState(void)
{
    InitEventData();
    ClearBag();
    ZeroPlayerPartyMons();
    gSaveBlock1Ptr->playerPartyCount = 0;
}

static void SetInfernapeTestSave(u16 starter, bool32 newSystem)
{
    ResetInfernapeTestState();
    VarSet(VAR_STARTER_MON, starter);
    if (newSystem)
        StarterOwnership_SetNewSystemMarker();
    else
        FlagClear(FLAG_SYSTEM_NEW_SINNOH);
    FlagClear(FLAG_INFERNAPE_STORY_DONE);
    FlagClear(FLAG_INFERNAPE_RELIC_KEPT_BY_NPC);
    FlagClear(FLAG_INFERNAPE_STORY_WARDEN_MET);
    VarSet(VAR_INFERNAPE_STORY_STATE, 0);
}

static void CreateTestPartyMon(u8 slot, enum Species species, u16 hp)
{
    CreateMon(&gParties[B_TRAINER_PLAYER][slot], species, 50, 0, OTID_STRUCT_PLAYER_ID);
    CalculateMonStats(&gParties[B_TRAINER_PLAYER][slot]);
    SetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_HP, &hp);
    if (slot + 1 > gPartiesCount[B_TRAINER_PLAYER])
        gPartiesCount[B_TRAINER_PLAYER] = slot + 1;
}

TEST("Infernape story: owner mapping follows the Sinnoh starter")
{
    SetInfernapeTestSave(0, TRUE);
    EXPECT_EQ(InfernapeStory_GetOwner(), INFERNAPE_OWNER_BLUE);

    SetInfernapeTestSave(1, TRUE);
    EXPECT_EQ(InfernapeStory_GetOwner(), INFERNAPE_OWNER_PLAYER);

    SetInfernapeTestSave(2, TRUE);
    EXPECT_EQ(InfernapeStory_GetOwner(), INFERNAPE_OWNER_THIRD);
}

TEST("Infernape story: unmarked and unknown saves have no owner")
{
    SetInfernapeTestSave(0, FALSE);
    EXPECT_EQ(InfernapeStory_GetOwner(), INFERNAPE_OWNER_NONE);

    SetInfernapeTestSave(3, TRUE);
    EXPECT_EQ(InfernapeStory_GetOwner(), INFERNAPE_OWNER_NONE);
}

TEST("Infernape story: character identities are Red, Leaf and Blue only")
{
    EXPECT_EQ(CharacterIdentity_GetPlayer(MALE), CHARACTER_RED);
    EXPECT_EQ(CharacterIdentity_GetPlayer(FEMALE), CHARACTER_LEAF);
    EXPECT_EQ(CharacterIdentity_GetRival(), CHARACTER_BLUE);
    EXPECT_EQ(CharacterIdentity_GetThirdTrainer(MALE), CHARACTER_LEAF);
    EXPECT_EQ(CharacterIdentity_GetThirdTrainer(FEMALE), CHARACTER_RED);
}

TEST("Infernape story: relic goes to the player only when the player owns Chimchar")
{
    SetInfernapeTestSave(1, TRUE);
    EXPECT(InfernapeStory_AwardRelic());
    EXPECT(CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1));
    EXPECT(!FlagGet(FLAG_INFERNAPE_RELIC_KEPT_BY_NPC));
}

TEST("Infernape story: NPC owners keep the relic and never fill the player Bag")
{
    SetInfernapeTestSave(0, TRUE);
    EXPECT(InfernapeStory_AwardRelic());
    EXPECT(!CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1));
    EXPECT(FlagGet(FLAG_INFERNAPE_RELIC_KEPT_BY_NPC));

    SetInfernapeTestSave(2, TRUE);
    EXPECT(InfernapeStory_AwardRelic());
    EXPECT(!CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1));
    EXPECT(FlagGet(FLAG_INFERNAPE_RELIC_KEPT_BY_NPC));

    SetInfernapeTestSave(1, FALSE);
    EXPECT(!InfernapeStory_AwardRelic());
    EXPECT(!CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1));
}

TEST("Infernape story: badge 6 and new-system marker gate the forest")
{
    const u8 *gateScript = OVERWORLD_SCRIPT(
        setvar VAR_RESULT, 0;
        goto_if_set FLAG_INFERNAPE_STORY_DONE, GateDone;
        goto_if_unset FLAG_SYSTEM_NEW_SINNOH, GateDone;
        goto_if_unset FLAG_BADGE06_GET, GateDone;
        setvar VAR_RESULT, 1;
      GateDone:
        end;
    );

    SetInfernapeTestSave(1, TRUE);
    FlagClear(FLAG_BADGE06_GET);
    RunScriptImmediately(gateScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 0);

    FlagSet(FLAG_BADGE06_GET);
    RunScriptImmediately(gateScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 1);

    SetInfernapeTestSave(1, FALSE);
    FlagSet(FLAG_BADGE06_GET);
    RunScriptImmediately(gateScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 0);

    SetInfernapeTestSave(1, TRUE);
    FlagSet(FLAG_BADGE06_GET);
    FlagSet(FLAG_INFERNAPE_STORY_DONE);
    RunScriptImmediately(gateScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 0);
}

TEST("Infernape story: completion prevents replay and persists in flags/vars")
{
    const u8 *triggerScript = OVERWORLD_SCRIPT(
        setvar VAR_RESULT, 0;
        goto_if_set FLAG_INFERNAPE_STORY_DONE, TriggerDone;
        goto_if_ne VAR_INFERNAPE_STORY_STATE, 1, TriggerDone;
        setvar VAR_RESULT, 1;
        setvar VAR_INFERNAPE_STORY_STATE, 2;
        setflag FLAG_INFERNAPE_STORY_DONE;
      TriggerDone:
        end;
    );

    SetInfernapeTestSave(1, TRUE);
    VarSet(VAR_INFERNAPE_STORY_STATE, 1);

    RunScriptImmediately(triggerScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 1);
    EXPECT(FlagGet(FLAG_INFERNAPE_STORY_DONE));
    EXPECT_EQ(VarGet(VAR_INFERNAPE_STORY_STATE), 2);

    RunScriptImmediately(triggerScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 0);
}

TEST("Infernape story: duel battle selects only the living player Infernape")
{
    SetInfernapeTestSave(1, TRUE);
    CreateTestPartyMon(0, SPECIES_STARAPTOR, 100);
    CreateTestPartyMon(1, SPECIES_INFERNAPE, 100);
    CreateTestPartyMon(2, SPECIES_FLOATZEL, 100);
    EXPECT_EQ(InfernapeStory_GetPlayerInfernapeSlot(), 1);

    CreateTestPartyMon(1, SPECIES_INFERNAPE, 0);
    EXPECT_EQ(InfernapeStory_GetPlayerInfernapeSlot(), INFERNAPE_PARTY_SLOT_NONE);

    SetInfernapeTestSave(1, TRUE);
    CreateTestPartyMon(0, SPECIES_STARAPTOR, 100);
    CreateTestPartyMon(2, SPECIES_FLOATZEL, 100);
    EXPECT_EQ(InfernapeStory_GetPlayerInfernapeSlot(), INFERNAPE_PARTY_SLOT_NONE);
}

TEST("Infernape story: duel flag is armed only for the Rillaboom battle")
{
    InfernapeStory_ArmDuelBattleSpecial();
    EXPECT(InfernapeStory_ConsumeDuelBattleFlag(TRAINER_RILLABOOM));

    InfernapeStory_ArmDuelBattleSpecial();
    EXPECT(InfernapeStory_ConsumeDuelBattleFlag(TRAINER_RILLABOOM));

    InfernapeStory_ArmDuelBattleSpecial();
    EXPECT(!InfernapeStory_ConsumeDuelBattleFlag(0));

    EXPECT(!InfernapeStory_ConsumeDuelBattleFlag(TRAINER_RILLABOOM));
    EXPECT_EQ(BATTLE_TYPE_INFERNAPE_DUEL, (1 << 14));
}

TEST("Infernape story: Chimchar debug setup prepares the player-owned scenario for Red and Leaf")
{
    static const u8 genders[] = { MALE, FEMALE };

    EXPECT(!Script_HasNoEffect(Debug_EventScript_StoryInfernapeChimchar));
    EXPECT(!Script_HasNoEffect(Debug_EventScript_StoryResetInfernapeState));

    for (u32 i = 0; i < ARRAY_COUNT(genders); i++)
    {
        SetInfernapeTestSave(1, TRUE);
        gSaveBlock2Ptr->playerGender = genders[i];
        FlagSet(FLAG_BADGE06_GET);
        CreateTestPartyMon(0, SPECIES_INFERNAPE, 150);
        CreateTestPartyMon(1, SPECIES_STARAPTOR, 100);
        CreateTestPartyMon(2, SPECIES_FLOATZEL, 100);

        EXPECT_EQ(InfernapeStory_GetOwner(), INFERNAPE_OWNER_PLAYER);
        EXPECT_EQ(InfernapeStory_GetPlayerInfernapeSlot(), 0);
        EXPECT(InfernapeStory_AwardRelic());
        EXPECT(CheckBagHasItem(ITEM_INFERNAPE_RELIC, 1));
        EXPECT(!FlagGet(FLAG_INFERNAPE_RELIC_KEPT_BY_NPC));
    }
}

TEST("Infernape story: story scripts have persistent effects")
{
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_CheckAccess));
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_Opening));
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_RillaboomConfrontation));
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_BattleSolo));
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_NpcVictory));
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_AfterBattle));
    EXPECT(!Script_HasNoEffect(AncientForest_EventScript_Reconciliation));
    EXPECT(!Script_HasNoEffect(Route121_EventScript_AncientForestWarden));
}

TEST("Infernape story: Rillaboom is a real single trainer and story partners are gone")
{
    const struct Trainer *rillaboom = GetTrainerStructFromId(TRAINER_RILLABOOM);

    EXPECT(rillaboom != NULL);
    EXPECT_EQ((u32)rillaboom->partySize, 1);
    EXPECT_EQ(rillaboom->party[0].species, SPECIES_RILLABOOM);
    EXPECT_EQ(PARTNER_COUNT, 3);
    EXPECT(PARTNER_RIVAL < PARTNER_COUNT);
}
