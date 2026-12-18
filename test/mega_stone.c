#include <stddef.h>
#include "global.h"
#include "mega_stone.h"
#include "fieldmap.h"
#include "field_move.h"
#include "party_menu.h"
#include "event_object_movement.h"
#include "pokemon.h"
#include "script.h"
#include "task.h"
#include "event_data.h"
#include "constants/battle.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/field_move.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/species.h"
#include "test/test.h"

struct MegaStoneTestWorldBackup
{
    struct MegaStoneSave save;
    struct Pokemon party[PARTY_SIZE];
    u8 partyCount;
    const struct MapLayout *mapLayout;
    struct BackupMapLayout backupMapLayout;
    u8 locationMapGroup;
    u8 locationMapNum;
    u8 playerObjId;
    u8 runningState;
    u8 tileTransitionState;
    bool8 badge1;
};

static struct MapLayout sTestWorldMapLayout;
static struct MegaStoneTestWorldBackup sTestWorldBackup;

static void BuildTestWorldMap(void)
{
    s32 x, y;
    u16 wall = PACK_ELEVATION(ELEVATION_DEFAULT) | PACK_COLLISION(1);
    u16 floor = PACK_ELEVATION(ELEVATION_DEFAULT);

    sTestWorldMapLayout.width = 20;
    sTestWorldMapLayout.height = 20;
    sTestWorldMapLayout.map = sBackupMapData;
    gBackupMapLayout.width = sTestWorldMapLayout.width + MAP_OFFSET_W;
    gBackupMapLayout.height = sTestWorldMapLayout.height + MAP_OFFSET_H;
    gBackupMapLayout.map = sBackupMapData;

    for (y = 0; y < gBackupMapLayout.height; y++)
    {
        for (x = 0; x < gBackupMapLayout.width; x++)
            sBackupMapData[x + y * gBackupMapLayout.width] = wall;
    }
    for (x = 0; x < gBackupMapLayout.width; x++)
        sBackupMapData[x + (5 + MAP_OFFSET) * gBackupMapLayout.width] = floor;
    gMapHeader.mapLayout = &sTestWorldMapLayout;
}

static void BeginMegaStoneCancelWorld(u8 stoneIndex, bool8 canCut)
{
    const u8 playerObjId = 0;
    const u8 monObjId = 1;
    const u8 blockerObjId = 2;

    sTestWorldBackup.save = gSaveBlock3Ptr->megaStones;
    memcpy(sTestWorldBackup.party, gParties[B_TRAINER_PLAYER], sizeof(sTestWorldBackup.party));
    sTestWorldBackup.partyCount = gPartiesCount[B_TRAINER_PLAYER];
    sTestWorldBackup.mapLayout = gMapHeader.mapLayout;
    sTestWorldBackup.backupMapLayout = gBackupMapLayout;
    sTestWorldBackup.locationMapGroup = gSaveBlock1Ptr->location.mapGroup;
    sTestWorldBackup.locationMapNum = gSaveBlock1Ptr->location.mapNum;
    sTestWorldBackup.playerObjId = gPlayerAvatar.objectEventId;
    sTestWorldBackup.runningState = gPlayerAvatar.runningState;
    sTestWorldBackup.tileTransitionState = gPlayerAvatar.tileTransitionState;
    sTestWorldBackup.badge1 = FlagGet(FLAG_BADGE01_GET);

    MegaStone_TestEnableMode(TRUE);
    ResetTasks();
    ScriptContext_Init();
    UnlockPlayerFieldControls();

    gSaveBlock3Ptr->megaStones.magic = MEGA_STONE_SAVE_MAGIC;
    gSaveBlock3Ptr->megaStones.version = MEGA_STONE_SAVE_VERSION;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    memset(gSaveBlock3Ptr->megaStones.pos, 0xFF, sizeof(gSaveBlock3Ptr->megaStones.pos));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0x20;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0x20;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].x = 17;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].y = 5;

    gSaveBlock1Ptr->location.mapGroup = 0x20;
    gSaveBlock1Ptr->location.mapNum = 0x20;

    memset(gParties[B_TRAINER_PLAYER], 0, sizeof(struct Pokemon) * PARTY_SIZE);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_SCEPTILE, 50, 0, OTID_STRUCT_PLAYER_ID);
    GiveMonInitialMoveset(&gParties[B_TRAINER_PLAYER][0]);
    if (canCut)
        SetMonMoveSlot(&gParties[B_TRAINER_PLAYER][0], MOVE_CUT, 0);
    if (canCut)
        FlagSet(FLAG_BADGE01_GET);
    else
        FlagClear(FLAG_BADGE01_GET);

    BuildTestWorldMap();

    gPlayerAvatar.objectEventId = playerObjId;
    gPlayerAvatar.runningState = NOT_MOVING;
    gPlayerAvatar.tileTransitionState = T_NOT_MOVING;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[blockerObjId], 0, sizeof(struct ObjectEvent));

    gObjectEvents[playerObjId].active = TRUE;
    gObjectEvents[playerObjId].mapGroup = 0x20;
    gObjectEvents[playerObjId].mapNum = 0x20;
    gObjectEvents[playerObjId].currentCoords.x = 13 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentElevation = ELEVATION_DEFAULT;
    gObjectEvents[playerObjId].previousElevation = ELEVATION_DEFAULT;

    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].mapGroup = 0x20;
    gObjectEvents[monObjId].mapNum = 0x20;
    gObjectEvents[monObjId].currentCoords.x = 13 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].currentElevation = ELEVATION_DEFAULT;
    gObjectEvents[monObjId].previousElevation = ELEVATION_DEFAULT;

    gObjectEvents[blockerObjId].active = TRUE;
    gObjectEvents[blockerObjId].graphicsId = OBJ_EVENT_GFX_CUTTABLE_TREE;
    gObjectEvents[blockerObjId].mapGroup = 0x20;
    gObjectEvents[blockerObjId].mapNum = 0x20;
    gObjectEvents[blockerObjId].currentCoords.x = 16 + MAP_OFFSET;
    gObjectEvents[blockerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[blockerObjId].currentElevation = ELEVATION_DEFAULT;
    gObjectEvents[blockerObjId].previousElevation = ELEVATION_DEFAULT;
}

static void EndMegaStoneCancelWorld(void)
{
    MegaStone_OnMapTransition();
    MegaStone_TestEnableMode(FALSE);
    ResetTasks();
    ScriptContext_Init();
    UnlockPlayerFieldControls();

    gSaveBlock3Ptr->megaStones = sTestWorldBackup.save;
    memcpy(gParties[B_TRAINER_PLAYER], sTestWorldBackup.party, sizeof(sTestWorldBackup.party));
    gPartiesCount[B_TRAINER_PLAYER] = sTestWorldBackup.partyCount;
    gMapHeader.mapLayout = sTestWorldBackup.mapLayout;
    gBackupMapLayout = sTestWorldBackup.backupMapLayout;
    gSaveBlock1Ptr->location.mapGroup = sTestWorldBackup.locationMapGroup;
    gSaveBlock1Ptr->location.mapNum = sTestWorldBackup.locationMapNum;
    gPlayerAvatar.objectEventId = sTestWorldBackup.playerObjId;
    gPlayerAvatar.runningState = sTestWorldBackup.runningState;
    gPlayerAvatar.tileTransitionState = sTestWorldBackup.tileTransitionState;
    if (sTestWorldBackup.badge1)
        FlagSet(FLAG_BADGE01_GET);
    else
        FlagClear(FLAG_BADGE01_GET);
    memset(&gObjectEvents[0], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[1], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[2], 0, sizeof(struct ObjectEvent));
}

static void AdvanceMegaStoneInteractionToPrompt(u8 playerObjId, u8 monObjId)
{
    u32 frame;

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessage(0), MEGA_STONE_TEST_MSG_SENSE);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    MegaStone_ScriptDone();

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_EMERGE);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_EXIT_POKEBALL);

    for (frame = 0; frame < 20 && MegaStone_TestGetPhase() != MEGA_STONE_TEST_PHASE_WAIT_PLAYER; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 15);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);
    EXPECT(!ArePlayerFieldControlsLocked());

    gObjectEvents[playerObjId].currentCoords.x = 14 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PROMPT);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 2);
    EXPECT_EQ(MegaStone_TestGetMessage(1), MEGA_STONE_TEST_MSG_BLOCKER);
    EXPECT(ArePlayerFieldControlsLocked());
}

TEST("Mega stones: all 92 stones are unique and valid")
{
    u16 errors = 0;
    u32 i, j;
    struct MegaStoneSave backup;

    backup = gSaveBlock3Ptr->megaStones;
    gSaveBlock3Ptr->megaStones.magic = 0;
    gSaveBlock3Ptr->megaStones.version = 0;
    MegaStone_EnsureInit();
    errors = MegaStone_DebugValidate();

    EXPECT_EQ(errors, 0);
    EXPECT_EQ(gSaveBlock3Ptr->megaStones.magic, MEGA_STONE_SAVE_MAGIC);
    EXPECT_EQ(gSaveBlock3Ptr->megaStones.version, MEGA_STONE_SAVE_VERSION);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT_EQ(MegaStone_GetCollectedCount(), 0);

    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        struct MegaStonePosition *a = &gSaveBlock3Ptr->megaStones.pos[i];
        for (j = i + 1; j < MEGA_STONE_COUNT; j++)
        {
            struct MegaStonePosition *b = &gSaveBlock3Ptr->megaStones.pos[j];
            EXPECT(!(a->mapGroup == b->mapGroup && a->mapNum == b->mapNum && a->x == b->x && a->y == b->y));
        }
    }

    gSaveBlock3Ptr->megaStones = backup;
}

TEST("Mega stones: compatibility uses form-change data and excludes special forms")
{
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_CHARIZARD, ITEM_CHARIZARDITE_X));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_CHARIZARD, ITEM_CHARIZARDITE_Y));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_MEWTWO, ITEM_MEWTWONITE_X));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_MEWTWO, ITEM_MEWTWONITE_Y));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_RAICHU, ITEM_RAICHUNITE_X));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_RAICHU, ITEM_RAICHUNITE_Y));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_ABSOL, ITEM_ABSOLITE));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_ABSOL, ITEM_ABSOLITE_Z));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_GARCHOMP, ITEM_GARCHOMPITE));
    EXPECT(MegaStone_CanSpeciesUseStone(SPECIES_LUCARIO, ITEM_LUCARIONITE));
    EXPECT(!MegaStone_CanSpeciesUseStone(SPECIES_CHARIZARD, ITEM_MEWTWONITE_X));
    EXPECT(!MegaStone_CanSpeciesUseStone(SPECIES_RAYQUAZA, ITEM_VENUSAURITE));
    EXPECT(!MegaStone_CanSpeciesUseStone(SPECIES_KYOGRE, ITEM_BLUE_ORB));
    EXPECT(!MegaStone_CanSpeciesUseStone(SPECIES_GROUDON, ITEM_RED_ORB));
}

TEST("Mega stones: any occupied party slot is eligible, including fainted mons; eggs are excluded")
{
    u8 slot = 0xFF;
    bool8 isEgg = TRUE;

    memset(&gParties[B_TRAINER_PLAYER][0], 0, sizeof(struct Pokemon) * PARTY_SIZE);
    gPartiesCount[B_TRAINER_PLAYER] = 0;

    EXPECT(!MegaStone_FindEligiblePartySlot(ITEM_CHARIZARDITE_X, &slot));

    CreateMon(&gParties[B_TRAINER_PLAYER][2], SPECIES_CHARIZARD, 50, 0, OTID_STRUCT_PLAYER_ID);
    gPartiesCount[B_TRAINER_PLAYER] = 3;
    SetMonData(&gParties[B_TRAINER_PLAYER][2], MON_DATA_HP, &(u16){0});
    EXPECT(MegaStone_FindEligiblePartySlot(ITEM_CHARIZARDITE_X, &slot));
    EXPECT_EQ(slot, 2);

    memset(&gParties[B_TRAINER_PLAYER][0], 0, sizeof(struct Pokemon) * PARTY_SIZE);
    gPartiesCount[B_TRAINER_PLAYER] = 0;
    CreateMon(&gParties[B_TRAINER_PLAYER][0], SPECIES_CHARIZARD, 5, 0, OTID_STRUCT_PLAYER_ID);
    gPartiesCount[B_TRAINER_PLAYER] = 1;
    SetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_IS_EGG, &isEgg);
    EXPECT(!MegaStone_FindEligiblePartySlot(ITEM_CHARIZARDITE_X, &slot));
}

TEST("Mega stones: active interaction blocks re-entry and restores player state on finish")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;

    MegaStone_TestSetInteractionPhase(MEGA_STONE_TEST_PHASE_APPROACH);
    EXPECT(MegaStone_IsInteractionActive());
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    ScriptContext_Init();
    gSaveBlock3Ptr->megaStones.discovered[0] |= 1;
    gPlayerAvatar.runningState = MOVING;
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;
    LockPlayerFieldControls();

    MegaStone_TestFinishInteraction();

    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT_EQ((u8)gPlayerAvatar.runningState, NOT_MOVING);
    EXPECT_EQ(gPlayerAvatar.tileTransitionState, T_NOT_MOVING);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT(MegaStone_IsDiscovered(0));
    EXPECT(!MegaStone_IsCollected(0));

    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    UnlockPlayerFieldControls();
}

TEST("Mega stones: sense message plays once before the mon spawns or moves and dismisses without approach")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u16 path[4];
    u32 frame;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].x = 9;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].y = 5;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 15 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 15 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 15 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 15 + MAP_OFFSET;

    path[0] = 15 | (15 << 8);
    path[1] = 16 | (15 << 8);
    path[2] = 17 | (15 << 8);
    path[3] = 18 | (15 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_SENSE, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 4);
    LockPlayerFieldControls();

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessage(0), MEGA_STONE_TEST_MSG_SENSE);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 0);
    EXPECT_EQ(MegaStone_TestGetIssuedActionCount(), 0);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 15);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 15);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 0);

    MegaStone_ScriptDone();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_EMERGE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 0);
    EXPECT_EQ(MegaStone_TestGetIssuedActionCount(), 1);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_EXIT_POKEBALL);

    for (frame = 0; frame < 20 && MegaStone_TestGetPhase() != MEGA_STONE_TEST_PHASE_WAIT_PLAYER; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 3);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ((s16)(gObjectEvents[playerObjId].currentCoords.x - MAP_OFFSET), 15);
    EXPECT_EQ((s16)(gObjectEvents[playerObjId].currentCoords.y - MAP_OFFSET), 15);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: mon walks to stone, waits in place, and does not walk back")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u16 path[4];
    u32 frame, i;
    u8 stepsAtArrival;
    u8 enterCount = 0;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].x = 9;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].y = 5;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    path[0] = 5 | (5 << 8);
    path[1] = 6 | (5 << 8);
    path[2] = 7 | (5 << 8);
    path[3] = 8 | (5 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_EMERGE, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 4);
    LockPlayerFieldControls();

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_APPROACH);

    for (frame = 0; frame < 20 && MegaStone_TestGetPhase() != MEGA_STONE_TEST_PHASE_WAIT_PLAYER; frame++)
        MegaStone_TestRunTaskFrame();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 8);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);
    EXPECT_EQ(MegaStone_TestGetPathIndex(), 4);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 3);
    EXPECT_EQ(MegaStone_TestGetIssuedStep(0), (u16)(6 | (5 << 8)));
    EXPECT_EQ(MegaStone_TestGetIssuedStep(1), (u16)(7 | (5 << 8)));
    EXPECT_EQ(MegaStone_TestGetIssuedStep(2), (u16)(8 | (5 << 8)));
    EXPECT(MegaStone_IsInteractionActive());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    stepsAtArrival = MegaStone_TestGetIssuedStepCount();
    for (frame = 0; frame < 5; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 8);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), stepsAtArrival);

    // Player steps must not restart the interaction while the mon waits.
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ(MegaStone_TestGetPathIndex(), 4);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), stepsAtArrival);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 8);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);

    // Moving closer but still far away, then moving away, must not retrigger.
    gObjectEvents[playerObjId].currentCoords.x = 6 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    EXPECT(!MegaStone_OnPlayerStep());
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 0);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), stepsAtArrival);

    gObjectEvents[playerObjId].currentCoords.x = 4 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    EXPECT(!MegaStone_OnPlayerStep());
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 0);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), stepsAtArrival);

    // Player catches up: discovery message appears; nothing is registered yet.
    gObjectEvents[playerObjId].currentCoords.x = 7 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_DISCOVERY_MSG);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessage(0), MEGA_STONE_TEST_MSG_DISCOVERED);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    // Catch-up transition happens only once; extra steps or frames do not repeat it.
    EXPECT(!MegaStone_OnPlayerStep());
    for (frame = 0; frame < 3; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_DISCOVERY_MSG);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    // Finish discovery message, reaction, and return to ball at current position.
    MegaStone_ScriptDone();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_REACT);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_EMOTE_EXCLAMATION_MARK);

    for (frame = 0; frame < 10 && MegaStone_TestGetPhase() != MEGA_STONE_TEST_PHASE_RETURN; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);
    EXPECT(gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 8);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(MegaStone_IsDiscovered(stoneIndex));
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 1);
    EXPECT(!MegaStone_IsCollected(stoneIndex));
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), stepsAtArrival);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    for (i = 0; i < MegaStone_TestGetIssuedActionCount(); i++)
    {
        if (MegaStone_TestGetIssuedAction(i) == MOVEMENT_ACTION_ENTER_POKEBALL)
            enterCount++;
    }
    EXPECT_EQ(enterCount, 1);

    // Extra frames and player steps after completion do not retrigger discovery.
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 1);
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: return to ball removes the mon after the animation and keeps cancel undiscovered")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 8 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_RETURN, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    LockPlayerFieldControls();

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);
    EXPECT(gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetIssuedActionCount(), 1);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_ENTER_POKEBALL);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 0);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 0);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: blocker stops the mon before the blocker and prompts only after catch-up")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u8 blockerObjId = 2;
    u16 path[3];
    u16 fullPath[4];
    u32 frame;

    fullPath[0] = 5 | (5 << 8);
    fullPath[1] = 6 | (5 << 8);
    fullPath[2] = 7 | (5 << 8);
    fullPath[3] = 8 | (5 << 8);
    EXPECT_EQ(MegaStone_TestPathStopBeforeTile(fullPath, 4, 7, 5), 2);
    EXPECT_EQ(MegaStone_TestPathStopBeforeTile(fullPath, 4, 6, 5), 1);

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].x = 8;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].y = 5;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[blockerObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 4 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 4 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[blockerObjId].active = TRUE;
    gObjectEvents[blockerObjId].currentCoords.x = 7 + MAP_OFFSET;
    gObjectEvents[blockerObjId].currentCoords.y = 5 + MAP_OFFSET;

    path[0] = 4 | (5 << 8);
    path[1] = 5 | (5 << 8);
    path[2] = 6 | (5 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_EMERGE, stoneIndex, 0, monObjId, blockerObjId, FIELD_MOVE_CUT);
    MegaStone_TestSetPath(path, 3);
    LockPlayerFieldControls();

    MegaStone_TestRunTaskFrame();
    for (frame = 0; frame < 20 && MegaStone_TestGetPhase() != MEGA_STONE_TEST_PHASE_WAIT_PLAYER; frame++)
        MegaStone_TestRunTaskFrame();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 6);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 2);
    EXPECT_EQ(MegaStone_TestGetIssuedStep(0), (u16)(5 | (5 << 8)));
    EXPECT_EQ(MegaStone_TestGetIssuedStep(1), (u16)(6 | (5 << 8)));
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 0);

    // Player is still two tiles away: the blocker prompt must not start yet.
    for (frame = 0; frame < 5; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 0);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 6);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);

    // Player catches up: now the blocker prompt launches.
    gObjectEvents[playerObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PROMPT);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessage(0), MEGA_STONE_TEST_MSG_BLOCKER);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 2);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PROMPT);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[blockerObjId], 0, sizeof(struct ObjectEvent));
    ScriptContext_Init();
    UnlockPlayerFieldControls();
}

TEST("Mega stones: cancelling the blocker prompt returns the mon to its ball without discovery")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 6 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 6 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_WAIT_PROMPT, stoneIndex, 0, monObjId, 2, FIELD_MOVE_CUT);
    LockPlayerFieldControls();

    gSpecialVar_0x8004 = 1; // YES: ignore and come back later
    MegaStone_BlockerPromptResult();
    MegaStone_ScriptDone();
    UnlockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);

    MegaStone_TestRunTaskFrame();
    EXPECT(gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetIssuedActionCount(), 1);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_ENTER_POKEBALL);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 0);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: no-means sad path returns the mon to its ball without discovery")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 6 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_SAD, stoneIndex, 0, monObjId, 2, FIELD_MOVE_CUT);
    LockPlayerFieldControls();

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SAD);
    EXPECT_EQ(MegaStone_TestGetIssuedActionCount(), 1);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_EMOTE_X);

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetIssuedAction(1), MOVEMENT_ACTION_ENTER_POKEBALL);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!ArePlayerFieldControlsLocked());

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: leaving the map during movement removes the mon and clears state")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u16 path[4];

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    path[0] = 5 | (5 << 8);
    path[1] = 6 | (5 << 8);
    path[2] = 7 | (5 << 8);
    path[3] = 8 | (5 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_EMERGE, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 4);
    LockPlayerFieldControls();
    gPlayerAvatar.runningState = MOVING;
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_APPROACH);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_APPROACH);
    EXPECT_EQ(MegaStone_TestGetIssuedStepCount(), 1);

    MegaStone_OnMapTransition();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT_EQ(MegaStone_TestGetPathLength(), 0);
    EXPECT_EQ((u8)gPlayerAvatar.runningState, NOT_MOVING);
    EXPECT_EQ(gPlayerAvatar.tileTransitionState, T_NOT_MOVING);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: leaving the map while waiting removes the mon and allows a fresh interaction")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u16 path[2];

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapGroup = 0xFF;
    gSaveBlock3Ptr->megaStones.pos[stoneIndex].mapNum = 0xFF;

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 1 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 8 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    path[0] = 5 | (5 << 8);
    path[1] = 8 | (5 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_WAIT_PLAYER, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 2);
    LockPlayerFieldControls();
    gPlayerAvatar.runningState = MOVING;
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);

    MegaStone_OnMapTransition();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT_EQ(MegaStone_TestGetPathLength(), 0);
    EXPECT_EQ((u8)gPlayerAvatar.runningState, NOT_MOVING);
    EXPECT_EQ(gPlayerAvatar.tileTransitionState, T_NOT_MOVING);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));

    // The undiscovered stone is eligible again on a fresh interaction.
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;
    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_SENSE, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 2);
    LockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessage(0), MEGA_STONE_TEST_MSG_SENSE);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: map transition preserves discovered and collected stones")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u8 discoveredIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 collectedIndex = MEGA_STONE_IDX_BLAZIKENITE;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    memset(gSaveBlock3Ptr->megaStones.pos, 0xFF, sizeof(gSaveBlock3Ptr->megaStones.pos));
    gSaveBlock3Ptr->megaStones.discovered[discoveredIndex >> 3] |= (1 << (discoveredIndex & 7));
    gSaveBlock3Ptr->megaStones.collected[collectedIndex >> 3] |= (1 << (collectedIndex & 7));

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_WAIT_PLAYER, discoveredIndex, 0, monObjId, 0xFF, 0xFF);
    LockPlayerFieldControls();

    MegaStone_OnMapTransition();

    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(MegaStone_IsDiscovered(discoveredIndex));
    EXPECT(!MegaStone_IsCollected(discoveredIndex));
    EXPECT(MegaStone_IsCollected(collectedIndex));
    EXPECT(!MegaStone_IsDiscovered(collectedIndex));
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 1);
    EXPECT_EQ(MegaStone_GetCollectedCount(), 1);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: leaving right after the sense message removes the mon and allows a fresh try")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u16 path[4];

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    memset(gSaveBlock3Ptr->megaStones.pos, 0xFF, sizeof(gSaveBlock3Ptr->megaStones.pos));

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[playerObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;
    path[0] = 5 | (5 << 8);
    path[1] = 6 | (5 << 8);
    path[2] = 7 | (5 << 8);
    path[3] = 8 | (5 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_SENSE, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 4);
    LockPlayerFieldControls();

    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);

    MegaStone_ScriptDone();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_EMERGE);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(0), MOVEMENT_ACTION_EXIT_POKEBALL);

    MegaStone_OnMapTransition();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT_EQ(MegaStone_TestGetPathLength(), 0);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));

    // Returning to the map with the stone undiscovered allows a fresh interaction.
    MegaStone_OnMapLoad();
    EXPECT(!gObjectEvents[monObjId].active);
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 5 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;
    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_SENSE, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 4);
    LockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 1);
    EXPECT_EQ(MegaStone_TestGetMessage(0), MEGA_STONE_TEST_MSG_SENSE);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: leaving before the discovery message is dismissed does not register discovery")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    memset(gSaveBlock3Ptr->megaStones.pos, 0xFF, sizeof(gSaveBlock3Ptr->megaStones.pos));

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 8 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_DISCOVERY_MSG, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    LockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_DISCOVERY_MSG);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_OnMapTransition();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));

    MegaStone_OnMapLoad();
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: repeated cleanup is safe and restores controls")
{
    struct MegaStoneSave backup = gSaveBlock3Ptr->megaStones;
    u8 savedRunningState = gPlayerAvatar.runningState;
    u8 savedTileTransitionState = gPlayerAvatar.tileTransitionState;
    u8 savedPlayerObj = gPlayerAvatar.objectEventId;
    u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    u8 playerObjId = 0;
    u8 monObjId = 1;
    u16 path[2];

    ScriptContext_Init();
    UnlockPlayerFieldControls();
    gSaveBlock3Ptr->megaStones = backup;
    memset(gSaveBlock3Ptr->megaStones.discovered, 0, sizeof(gSaveBlock3Ptr->megaStones.discovered));
    memset(gSaveBlock3Ptr->megaStones.collected, 0, sizeof(gSaveBlock3Ptr->megaStones.collected));
    memset(gSaveBlock3Ptr->megaStones.pos, 0xFF, sizeof(gSaveBlock3Ptr->megaStones.pos));

    gPlayerAvatar.objectEventId = playerObjId;
    memset(&gObjectEvents[playerObjId], 0, sizeof(struct ObjectEvent));
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    gObjectEvents[monObjId].active = TRUE;
    gObjectEvents[monObjId].localId = LOCALID_MEGA_STONE_MON;
    gObjectEvents[monObjId].currentCoords.x = 8 + MAP_OFFSET;
    gObjectEvents[monObjId].currentCoords.y = 5 + MAP_OFFSET;
    path[0] = 5 | (5 << 8);
    path[1] = 8 | (5 << 8);

    MegaStone_TestEnableMode(TRUE);
    MegaStone_TestSetupInteraction(MEGA_STONE_TEST_PHASE_WAIT_PLAYER, stoneIndex, 0, monObjId, 0xFF, 0xFF);
    MegaStone_TestSetPath(path, 2);
    LockPlayerFieldControls();
    gPlayerAvatar.runningState = MOVING;
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;

    MegaStone_OnMapTransition();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT_EQ((u8)gPlayerAvatar.runningState, NOT_MOVING);
    EXPECT_EQ(gPlayerAvatar.tileTransitionState, T_NOT_MOVING);
    EXPECT(!ArePlayerFieldControlsLocked());

    MegaStone_OnMapTransition();
    MegaStone_OnMapLoad();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT_EQ((u8)gPlayerAvatar.runningState, NOT_MOVING);
    EXPECT_EQ(gPlayerAvatar.tileTransitionState, T_NOT_MOVING);
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_TestEnableMode(FALSE);
    gSaveBlock3Ptr->megaStones = backup;
    gPlayerAvatar.runningState = savedRunningState;
    gPlayerAvatar.tileTransitionState = savedTileTransitionState;
    gPlayerAvatar.objectEventId = savedPlayerObj;
    memset(&gObjectEvents[monObjId], 0, sizeof(struct ObjectEvent));
    UnlockPlayerFieldControls();
}

TEST("Mega stones: blocker cancel suppresses the same stone until the player leaves its radius, then allows retry")
{
    const u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    const u8 playerObjId = 0;
    const u8 monObjId = 1;
    u32 frame;

    BeginMegaStoneCancelWorld(stoneIndex, TRUE);

    EXPECT(MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT(MegaStone_TestHasTask());
    EXPECT(MegaStone_IsInteractionActive());
    EXPECT(ArePlayerFieldControlsLocked());

    AdvanceMegaStoneInteractionToPrompt(playerObjId, monObjId);

    gSpecialVar_0x8004 = 1; // YES: ignore and come back later
    MegaStone_BlockerPromptResult();
    MegaStone_ScriptDone();
    UnlockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);

    MegaStone_TestRunTaskFrame();
    EXPECT(gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT_EQ(MegaStone_GetCollectedCount(), 0);

    gPlayerAvatar.runningState = MOVING;
    gPlayerAvatar.tileTransitionState = T_TILE_CENTER;
    MegaStone_TestRunTaskFrame();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT_EQ(MegaStone_TestGetMonObjId(), 0xFF);
    EXPECT(!MegaStone_TestHasTask());
    EXPECT(!MegaStone_IsInteractionActive());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ((u8)gPlayerAvatar.runningState, NOT_MOVING);
    EXPECT_EQ(gPlayerAvatar.tileTransitionState, T_NOT_MOVING);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT_EQ(MegaStone_GetCollectedCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));
    EXPECT(!MegaStone_IsCollected(stoneIndex));

    // An ordinary step away while still inside the detection radius must not retrigger.
    gObjectEvents[playerObjId].currentCoords.x = 13 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_TestHasTask());
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 2);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    // Leaving the detection radius clears suppression, but is not itself a trigger.
    gObjectEvents[playerObjId].currentCoords.x = 6 + MAP_OFFSET;
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_TestHasTask());

    // Re-entering the radius is an intentional retry and starts a fresh interaction.
    gObjectEvents[playerObjId].currentCoords.x = 7 + MAP_OFFSET;
    EXPECT(MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SENSE);
    EXPECT(MegaStone_TestHasTask());
    EXPECT(ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));
    EXPECT(!MegaStone_IsCollected(stoneIndex));

    // Give the retry interaction a moment to complete cleanly under test mode.
    for (frame = 0; frame < 3; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 3);
    EXPECT_EQ(MegaStone_TestGetMessage(2), MEGA_STONE_TEST_MSG_SENSE);

    EndMegaStoneCancelWorld();
}

TEST("Mega stones: insufficient field-move cancellation also suppresses immediate retrigger")
{
    const u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    const u8 playerObjId = 0;
    const u8 monObjId = 1;

    BeginMegaStoneCancelWorld(stoneIndex, FALSE);

    EXPECT(MegaStone_OnPlayerStep());
    AdvanceMegaStoneInteractionToPrompt(playerObjId, monObjId);

    gSpecialVar_0x8004 = 0; // NO: attempt the blocker
    MegaStone_BlockerPromptResult();
    MegaStone_ScriptDone();
    UnlockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_NOMEANS);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 3);
    EXPECT_EQ(MegaStone_TestGetMessage(2), MEGA_STONE_TEST_MSG_NO_MEANS);

    MegaStone_ScriptDone();
    UnlockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SAD);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_SAD);
    EXPECT_EQ(MegaStone_TestGetIssuedAction(1), MOVEMENT_ACTION_EMOTE_X);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetIssuedAction(2), MOVEMENT_ACTION_ENTER_POKEBALL);
    MegaStone_TestRunTaskFrame();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT(!MegaStone_TestHasTask());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);
    EXPECT_EQ(MegaStone_GetCollectedCount(), 0);
    EXPECT(!MegaStone_IsDiscovered(stoneIndex));
    EXPECT(!MegaStone_IsCollected(stoneIndex));

    gObjectEvents[playerObjId].currentCoords.x = 13 + MAP_OFFSET;
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!MegaStone_TestHasTask());
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    EndMegaStoneCancelWorld();
}

TEST("Mega stones: successful Cut path still discovers the stone and clears suppression")
{
    const u8 stoneIndex = MEGA_STONE_IDX_SCEPTILITE;
    const u8 playerObjId = 0;
    const u8 monObjId = 1;
    const u8 blockerObjId = 2;
    u32 frame;

    BeginMegaStoneCancelWorld(stoneIndex, TRUE);

    EXPECT(MegaStone_OnPlayerStep());
    AdvanceMegaStoneInteractionToPrompt(playerObjId, monObjId);

    gSpecialVar_0x8004 = 0; // NO: use Cut on the blocker
    MegaStone_BlockerPromptResult();
    MegaStone_ScriptDone();
    UnlockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_FIELDMOVE);
    EXPECT(ArePlayerFieldControlsLocked());

    MegaStone_TestRunTaskFrame();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_FIELDMOVE);

    // Simulate the Cut script finishing: tree removed, script context ended, controls released.
    gObjectEvents[blockerObjId].active = FALSE;
    ScriptContext_Init();
    UnlockPlayerFieldControls();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_APPROACH);

    for (frame = 0; frame < 20 && MegaStone_TestGetPhase() != MEGA_STONE_TEST_PHASE_WAIT_PLAYER; frame++)
        MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_WAIT_PLAYER);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.x - MAP_OFFSET), 16);
    EXPECT_EQ((s16)(gObjectEvents[monObjId].currentCoords.y - MAP_OFFSET), 5);
    EXPECT(!ArePlayerFieldControlsLocked());

    gObjectEvents[playerObjId].currentCoords.x = 15 + MAP_OFFSET;
    gObjectEvents[playerObjId].currentCoords.y = 5 + MAP_OFFSET;
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_DISCOVERY_MSG);
    EXPECT_EQ(MegaStone_TestGetMessageCount(), 3);
    EXPECT_EQ(MegaStone_TestGetMessage(2), MEGA_STONE_TEST_MSG_DISCOVERED);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 0);

    MegaStone_ScriptDone();
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_REACT);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetIssuedAction(1), MOVEMENT_ACTION_EMOTE_EXCLAMATION_MARK);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_RETURN);
    MegaStone_TestRunTaskFrame();
    EXPECT_EQ(MegaStone_TestGetIssuedAction(2), MOVEMENT_ACTION_ENTER_POKEBALL);
    MegaStone_TestRunTaskFrame();

    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT(!gObjectEvents[monObjId].active);
    EXPECT(!MegaStone_TestHasTask());
    EXPECT(!ArePlayerFieldControlsLocked());
    EXPECT(MegaStone_IsDiscovered(stoneIndex));
    EXPECT(!MegaStone_IsCollected(stoneIndex));
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 1);
    EXPECT_EQ(MegaStone_GetCollectedCount(), 0);

    gObjectEvents[playerObjId].currentCoords.x = 14 + MAP_OFFSET;
    EXPECT(!MegaStone_OnPlayerStep());
    EXPECT_EQ(MegaStone_TestGetPhase(), MEGA_STONE_TEST_PHASE_IDLE);
    EXPECT_EQ(MegaStone_GetDiscoveredCount(), 1);

    EndMegaStoneCancelWorld();
}

TEST("Mega stones: save layout preserves dexNavChain and stores 400-byte payload")
{
    EXPECT_EQ(sizeof(struct MegaStoneSave), 400);
    EXPECT_EQ(offsetof(struct MegaStoneSave, discovered), 5);
    EXPECT_EQ(offsetof(struct MegaStoneSave, collected), 17);
    EXPECT_EQ(offsetof(struct MegaStoneSave, pos), 32);
    EXPECT_EQ(offsetof(struct SaveBlock3, dexNavChain), 0);
    EXPECT_EQ(offsetof(struct SaveBlock3, megaStones), 4);
}
