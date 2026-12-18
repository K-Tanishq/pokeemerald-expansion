#include "global.h"
#include "constants/mega_stones.h"
#include "constants/maps.h"
#include "mega_stone.h"
#include "data/mega_stones.h"
#include "fieldmap.h"
#include "field_screen_effect.h"
#include "overworld.h"
#include "event_object_movement.h"
#include "event_data.h"
#include "field_player_avatar.h"
#include "field_message_box.h"
#include "field_move.h"
#include "party_menu.h"
#include "item.h"
#include "pokemon.h"
#include "script.h"
#include "string_util.h"
#include "task.h"
#include "constants/battle.h"
#include "constants/event_object_movement.h"
#include "constants/event_objects.h"
#include "constants/field_move.h"
#include "constants/moves.h"

extern const u8 EventScript_MegaStone_Sense[];
extern const u8 EventScript_MegaStone_Discovered[];
extern const u8 EventScript_MegaStone_BlockerPrompt[];
extern const u8 EventScript_MegaStone_NoMeans[];
extern const u8 EventScript_MegaStone_Collect[];
extern const u8 EventScript_CutTree[];
extern const u8 EventScript_RockSmash[];
extern const u8 EventScript_StrengthBoulder[];

STATIC_ASSERT(sizeof(struct MegaStoneSave) == 400, MegaStoneSaveSize);
STATIC_ASSERT(sizeof(struct MegaStonePosition) == 4, MegaStonePositionSize);

#define MEGA_STONE_BFS_MAX_NODES 2048
#define MEGA_STONE_MAX_PATH 256
#define MEGA_STONE_NO_OBJECT 0xFF
#define MEGA_STONE_NO_FIELD_MOVE 0xFF

struct MegaBfsNode
{
    u8 x;
    u8 y;
    u16 parent;
};

enum MegaStonePhase
{
    MS_PHASE_IDLE = 0,
    MS_PHASE_SENSE,
    MS_PHASE_EMERGE,
    MS_PHASE_APPROACH,
    MS_PHASE_WAIT_PLAYER,
    MS_PHASE_DISCOVERY_MSG,
    MS_PHASE_REACT,
    MS_PHASE_RETURN,
    MS_PHASE_SAD,
    MS_PHASE_WAIT_PROMPT,
    MS_PHASE_WAIT_NOMEANS,
    MS_PHASE_WAIT_FIELDMOVE,
};

#define MS_RETURN_CANCEL 0
#define MS_RETURN_DISCOVER 1

#define MS_MSG_SENSE 1
#define MS_MSG_DISCOVERED 2
#define MS_MSG_BLOCKER 3
#define MS_MSG_NO_MEANS 4

struct MegaStoneRuntime
{
    u8 phase;
    u8 stoneIndex;
    u8 monSlot;
    u8 monObjId;
    u8 fieldMove;
    u8 movePending;
    u8 pendingX;
    u8 pendingY;
    u8 blockerObjId;
    u8 blockerLocalId;
    u8 choice;
    u8 scriptIssued;
    u8 scriptDone;
    u8 ownScriptActive;
    u8 timer;
    u8 emoteIssued;
    u8 sadIssued;
    u8 returnReason;
    u8 returnIssued;
    u8 destX;
    u8 destY;
    s16 pathIndex;
    s16 pathLength;
};

static EWRAM_DATA struct MegaStoneRuntime sRuntime = {0};
static EWRAM_DATA struct MegaBfsNode sBfsNodes[MEGA_STONE_BFS_MAX_NODES];
static EWRAM_DATA u8 sBfsVisited[(MAX_MAP_DATA_SIZE + 7) / 8];
static EWRAM_DATA u16 sPath[MEGA_STONE_MAX_PATH];
static EWRAM_DATA u8 sTaskId = 0;
static EWRAM_DATA u8 sTaskActive = 0;
static EWRAM_DATA u8 sSuppressedStonePlusOne = 0;
static EWRAM_DATA u8 sSuppressedMapGroup = 0;
static EWRAM_DATA u8 sSuppressedMapNum = 0;

#if TESTING
#define MEGA_STONE_TEST_STEP_LOG 32
#define MEGA_STONE_TEST_ACTION_LOG 16
#define MEGA_STONE_TEST_MESSAGE_LOG 16
static bool8 sTestMode = FALSE;
static u16 sTestIssuedSteps[MEGA_STONE_TEST_STEP_LOG];
static u8 sTestIssuedStepCount = 0;
static u8 sTestIssuedActions[MEGA_STONE_TEST_ACTION_LOG];
static u8 sTestIssuedActionCount = 0;
static u8 sTestMessages[MEGA_STONE_TEST_MESSAGE_LOG];
static u8 sTestMessageCount = 0;

static void MegaStone_TestRecordMessage(u8 message)
{
    if (sTestMessageCount < MEGA_STONE_TEST_MESSAGE_LOG)
        sTestMessages[sTestMessageCount++] = message;
}

static void MegaStone_TestRecordStep(s16 x, s16 y)
{
    if (sTestIssuedStepCount < MEGA_STONE_TEST_STEP_LOG)
        sTestIssuedSteps[sTestIssuedStepCount++] = (u16)x | ((u16)y << 8);
}

static void MegaStone_TestRecordAction(u8 action)
{
    if (sTestIssuedActionCount < MEGA_STONE_TEST_ACTION_LOG)
        sTestIssuedActions[sTestIssuedActionCount++] = action;
}
#endif

static void Task_MegaStoneInteraction(u8 taskId);
static void MegaStone_SpawnVisibleStonesForCurrentMap(void);
static void ResetInteractionRuntime(void);
static void ClearInteractionSuppression(void);
static void UpdateSuppressionAfterInteraction(void);
static void FinishInteractionAndUnlock(u8 taskId);
static bool8 IsInteractionActive(void);
static s16 PathStopBeforeTile(const u16 *path, s16 length, s16 tileX, s16 tileY);

static s16 AbsS16(s16 value)
{
    return value < 0 ? -value : value;
}

static struct MegaStoneSave *GetMegaStoneSave(void)
{
    return &gSaveBlock3Ptr->megaStones;
}

static bool8 MegaStoneBitsetGet(const u8 *bits, u8 index)
{
    return (bits[index >> 3] & (1 << (index & 7))) != 0;
}

static void MegaStoneBitsetSet(u8 *bits, u8 index, bool8 value)
{
    if (value)
        bits[index >> 3] |= (1 << (index & 7));
    else
        bits[index >> 3] &= ~(1 << (index & 7));
}

static void ClearInteractionSuppression(void)
{
    sSuppressedStonePlusOne = 0;
    sSuppressedMapGroup = 0;
    sSuppressedMapNum = 0;
}

static void UpdateSuppressionAfterInteraction(void)
{
    u8 index = sRuntime.stoneIndex;
    struct MegaStoneSave *save;

    if (sRuntime.phase == MS_PHASE_IDLE || index >= MEGA_STONE_COUNT)
    {
        ClearInteractionSuppression();
        return;
    }

    save = GetMegaStoneSave();
    if (MegaStoneBitsetGet(save->discovered, index)
     || MegaStoneBitsetGet(save->collected, index))
    {
        ClearInteractionSuppression();
        return;
    }

    sSuppressedStonePlusOne = index + 1;
    sSuppressedMapGroup = gSaveBlock1Ptr->location.mapGroup;
    sSuppressedMapNum = gSaveBlock1Ptr->location.mapNum;
}

static u32 MegaStoneNextRandom(u32 *state)
{
    u32 x = *state;
    if (x == 0)
        x = 0x6D2B79F5;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *state = x;
    return x;
}

static void MegaStone_GeneratePlacements(void)
{
    struct MegaStoneSave *save = GetMegaStoneSave();
    u8 candidateUsed[(ARRAY_COUNT(sMegaStoneCandidates) + 7) / 8];
    u32 seed = 0x4D454741;
    u32 i;

    memset(candidateUsed, 0, sizeof(candidateUsed));

    for (i = 0; i < TRAINER_ID_LENGTH; i++)
        seed = seed * 33u + gSaveBlock2Ptr->playerTrainerId[i];

    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        const struct MegaStoneDef *def = &sMegaStoneDefs[i];
        struct MegaStonePosition *pos = &save->pos[i];

        if (def->placementMode == MEGA_STONE_PLACEMENT_FIXED)
        {
            pos->mapGroup = def->fixedMapGroup;
            pos->mapNum = def->fixedMapNum;
            pos->x = def->fixedX;
            pos->y = def->fixedY;
        }
        else
        {
            u32 candidate;
            do
            {
                candidate = MegaStoneNextRandom(&seed) % ARRAY_COUNT(sMegaStoneCandidates);
            } while (MegaStoneBitsetGet(candidateUsed, candidate));

            MegaStoneBitsetSet(candidateUsed, candidate, TRUE);
            pos->mapGroup = MAP_GROUP(sMegaStoneCandidates[candidate].mapId);
            pos->mapNum = MAP_NUM(sMegaStoneCandidates[candidate].mapId);
            pos->x = sMegaStoneCandidates[candidate].x;
            pos->y = sMegaStoneCandidates[candidate].y;
        }
    }
}

void MegaStone_InitNewGame(void)
{
    struct MegaStoneSave *save = GetMegaStoneSave();

    memset(save, 0, sizeof(*save));
    save->magic = MEGA_STONE_SAVE_MAGIC;
    save->version = MEGA_STONE_SAVE_VERSION;
    MegaStone_GeneratePlacements();
}

void MegaStone_EnsureInit(void)
{
    struct MegaStoneSave *save = GetMegaStoneSave();

    if (save->magic != MEGA_STONE_SAVE_MAGIC || save->version != MEGA_STONE_SAVE_VERSION)
        MegaStone_InitNewGame();
}

bool32 MegaStone_IsDiscovered(u8 index)
{
    if (index >= MEGA_STONE_COUNT)
        return FALSE;
    return MegaStoneBitsetGet(GetMegaStoneSave()->discovered, index) != 0;
}

bool32 MegaStone_IsCollected(u8 index)
{
    if (index >= MEGA_STONE_COUNT)
        return FALSE;
    return MegaStoneBitsetGet(GetMegaStoneSave()->collected, index) != 0;
}

u16 MegaStone_GetDiscoveredCount(void)
{
    u16 i, count = 0;
    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        if (MegaStone_IsDiscovered(i))
            count++;
    }
    return count;
}

u16 MegaStone_GetCollectedCount(void)
{
    u16 i, count = 0;
    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        if (MegaStone_IsCollected(i))
            count++;
    }
    return count;
}

bool32 MegaStone_CanSpeciesUseStone(enum Species species, enum Item item)
{
    const struct FormChange *formChanges;
    u32 i;

    if (species == SPECIES_NONE || item == ITEM_NONE)
        return FALSE;

    formChanges = GetSpeciesFormChanges(species);
    if (formChanges == NULL)
        return FALSE;

    for (i = 0; formChanges[i].method != FORM_CHANGE_TERMINATOR; i++)
    {
        if (formChanges[i].method == FORM_CHANGE_BATTLE_MEGA_EVOLUTION_ITEM
         && formChanges[i].param1 == item
         && formChanges[i].targetSpecies != species)
            return TRUE;
    }

    return FALSE;
}

bool32 MegaStone_IsInteractionActive(void)
{
    return IsInteractionActive();
}

#if TESTING
void MegaStone_TestSetInteractionPhase(u8 phase)
{
    ResetInteractionRuntime();
    ClearInteractionSuppression();
    sTaskActive = FALSE;
    sTaskId = TASK_NONE;
    sRuntime.phase = phase;
}

void MegaStone_TestFinishInteraction(void)
{
    FinishInteractionAndUnlock(TASK_NONE);
}

void MegaStone_TestEnableMode(bool8 enable)
{
    sTestMode = enable;
    sTestIssuedStepCount = 0;
    sTestIssuedActionCount = 0;
    sTestMessageCount = 0;
}

void MegaStone_TestSetupInteraction(u8 phase, u8 stoneIndex, u8 monSlot, u8 monObjId, u8 blockerObjId, u8 fieldMove)
{
    ResetInteractionRuntime();
    ClearInteractionSuppression();
    sTaskActive = FALSE;
    sTaskId = TASK_NONE;
    sRuntime.phase = phase;
    sRuntime.stoneIndex = stoneIndex;
    sRuntime.monSlot = monSlot;
    sRuntime.monObjId = monObjId;
    sRuntime.blockerObjId = blockerObjId;
    sRuntime.fieldMove = fieldMove;
}

void MegaStone_TestSetPath(const u16 *path, s16 length)
{
    s16 i;

    for (i = 0; i < length && i < MEGA_STONE_MAX_PATH; i++)
        sPath[i] = path[i];
    sRuntime.pathLength = length;
    sRuntime.pathIndex = 0;
    sRuntime.movePending = FALSE;
}

void MegaStone_TestRunTaskFrame(void)
{
    Task_MegaStoneInteraction(TASK_NONE);
}

s16 MegaStone_TestPathStopBeforeTile(const u16 *path, s16 length, s16 tileX, s16 tileY)
{
    return PathStopBeforeTile(path, length, tileX, tileY);
}

u8 MegaStone_TestGetPhase(void)
{
    return sRuntime.phase;
}

s16 MegaStone_TestGetPathIndex(void)
{
    return sRuntime.pathIndex;
}

s16 MegaStone_TestGetPathLength(void)
{
    return sRuntime.pathLength;
}

u8 MegaStone_TestGetIssuedStepCount(void)
{
    return sTestIssuedStepCount;
}

u16 MegaStone_TestGetIssuedStep(u8 index)
{
    return index < sTestIssuedStepCount ? sTestIssuedSteps[index] : 0xFFFF;
}

u8 MegaStone_TestGetIssuedActionCount(void)
{
    return sTestIssuedActionCount;
}

u8 MegaStone_TestGetIssuedAction(u8 index)
{
    return index < sTestIssuedActionCount ? sTestIssuedActions[index] : MOVEMENT_ACTION_NONE;
}

u8 MegaStone_TestGetMessageCount(void)
{
    return sTestMessageCount;
}

u8 MegaStone_TestGetMessage(u8 index)
{
    return index < sTestMessageCount ? sTestMessages[index] : 0;
}

u8 MegaStone_TestGetMonObjId(void)
{
    return sRuntime.monObjId;
}

bool32 MegaStone_TestHasTask(void)
{
    return FindTaskIdByFunc(Task_MegaStoneInteraction) != TASK_NONE;
}
#endif

bool32 MegaStone_FindEligiblePartySlot(enum Item item, u8 *slotOut)
{
    u32 i;

    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        enum Species species = GetMonData(mon, MON_DATA_SPECIES);

        if (species == SPECIES_NONE)
            continue;
        if (GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        if (MegaStone_CanSpeciesUseStone(species, item))
        {
            *slotOut = i;
            return TRUE;
        }
    }

    return FALSE;
}

static bool8 PartyCanUseFieldMove(enum FieldMove fieldMove)
{
    enum Move move;
    u32 i;

    if (!IsFieldMoveUnlocked(fieldMove))
        return FALSE;

    move = FieldMove_GetMoveId(fieldMove);
    for (i = 0; i < PARTY_SIZE; i++)
    {
        struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][i];
        enum Species species = GetMonData(mon, MON_DATA_SPECIES);

        if (species == SPECIES_NONE)
            continue;
        if (GetMonData(mon, MON_DATA_IS_EGG))
            continue;
        if (MonKnowsMove(mon, move))
            return TRUE;
    }

    return FALSE;
}

static u8 GetFieldMoveForObject(const struct ObjectEvent *objectEvent)
{
    switch (objectEvent->graphicsId)
    {
    case OBJ_EVENT_GFX_CUTTABLE_TREE:
        return FIELD_MOVE_CUT;
    case OBJ_EVENT_GFX_BREAKABLE_ROCK:
        return FIELD_MOVE_ROCK_SMASH;
    case OBJ_EVENT_GFX_PUSHABLE_BOULDER:
        return FIELD_MOVE_STRENGTH;
    default:
        return MEGA_STONE_NO_FIELD_MOVE;
    }
}

static bool8 IsRawTileInBounds(s16 x, s16 y)
{
    if (x < 0 || y < 0)
        return FALSE;
    if (x >= gMapHeader.mapLayout->width || y >= gMapHeader.mapLayout->height)
        return FALSE;
    return TRUE;
}

static bool8 IsRawTilePassable(s16 x, s16 y, u8 startElevation, s16 ignoreObject, s16 stoneX, s16 stoneY)
{
    u8 elevation;
    u32 i;

    if (!IsRawTileInBounds(x, y))
        return FALSE;
    if (x == stoneX && y == stoneY)
        return FALSE;

    if (MapGridGetCollisionAt(x + MAP_OFFSET, y + MAP_OFFSET) != COLLISION_NONE)
        return FALSE;

    elevation = MapGridGetElevationAt(x + MAP_OFFSET, y + MAP_OFFSET);
    if (elevation != startElevation
     && elevation != ELEVATION_TRANSITION
     && startElevation != ELEVATION_TRANSITION)
        return FALSE;

    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *objectEvent = &gObjectEvents[i];

        if (!objectEvent->active || objectEvent->invisible)
            continue;
        if ((s16)i == ignoreObject)
            continue;
        if (i == gPlayerAvatar.objectEventId)
            continue;
        if (i == sRuntime.monObjId)
            continue;
        if (objectEvent->currentCoords.x - MAP_OFFSET == x
         && objectEvent->currentCoords.y - MAP_OFFSET == y)
            return FALSE;
    }

    return TRUE;
}

static void BfsMarkVisited(s32 index)
{
    sBfsVisited[index >> 3] |= (1 << (index & 7));
}

static bool8 BfsIsVisited(s32 index)
{
    return (sBfsVisited[index >> 3] & (1 << (index & 7))) != 0;
}

static bool8 MegaStone_FindPathRaw(s16 startX, s16 startY, s16 stoneX, s16 stoneY, u8 startElevation, s16 ignoreObject)
{
    static const s8 sDx[4] = { 0, 0, -1, 1 };
    static const s8 sDy[4] = { -1, 1, 0, 0 };
    s32 width = gMapHeader.mapLayout->width;
    u16 head = 0, tail = 0;
    u16 found = 0xFFFF;
    u32 i;

    if (!IsRawTileInBounds(startX, startY))
        return FALSE;

    memset(sBfsVisited, 0, sizeof(sBfsVisited));

    sBfsNodes[tail].x = startX;
    sBfsNodes[tail].y = startY;
    sBfsNodes[tail].parent = 0xFFFF;
    BfsMarkVisited(startY * width + startX);
    tail++;

    while (head < tail)
    {
        u16 nodeIndex = head++;
        s16 x = sBfsNodes[nodeIndex].x;
        s16 y = sBfsNodes[nodeIndex].y;

        if ((AbsS16(x - stoneX) + AbsS16(y - stoneY)) == 1)
        {
            found = nodeIndex;
            break;
        }

        for (i = 0; i < 4; i++)
        {
            s16 nx = x + sDx[i];
            s16 ny = y + sDy[i];
            s32 visitedIndex;

            if (!IsRawTilePassable(nx, ny, startElevation, ignoreObject, stoneX, stoneY))
                continue;

            visitedIndex = ny * width + nx;
            if (visitedIndex < 0 || visitedIndex >= (s32)MAX_MAP_DATA_SIZE)
                continue;
            if (BfsIsVisited(visitedIndex))
                continue;

            if (tail >= MEGA_STONE_BFS_MAX_NODES)
                continue;

            BfsMarkVisited(visitedIndex);
            sBfsNodes[tail].x = nx;
            sBfsNodes[tail].y = ny;
            sBfsNodes[tail].parent = nodeIndex;
            tail++;
        }
    }

    if (found == 0xFFFF)
        return FALSE;

    {
        u16 count = 0;
        u16 node = found;

        while (TRUE)
        {
            if (count >= MEGA_STONE_MAX_PATH)
                return FALSE;
            sPath[count++] = sBfsNodes[node].x | (sBfsNodes[node].y << 8);
            if (sBfsNodes[node].parent == 0xFFFF)
                break;
            node = sBfsNodes[node].parent;
        }

        for (i = 0; i < count / 2; i++)
        {
            u16 temp = sPath[i];
            sPath[i] = sPath[count - 1 - i];
            sPath[count - 1 - i] = temp;
        }
        sRuntime.pathLength = count;
    }

    return TRUE;
}

static s16 PathStopBeforeTile(const u16 *path, s16 length, s16 tileX, s16 tileY)
{
    s16 i;

    for (i = 1; i < length; i++)
    {
        if ((path[i] & 0xFF) == tileX && (path[i] >> 8) == tileY)
            return i;
    }
    return length;
}

static bool8 FindFieldMoveBlocker(s16 startX, s16 startY, s16 stoneX, s16 stoneY, u8 startElevation)
{
    u32 i;

    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *objectEvent = &gObjectEvents[i];
        u8 fieldMove;

        if (!objectEvent->active || objectEvent->invisible)
            continue;

        fieldMove = GetFieldMoveForObject(objectEvent);
        if (fieldMove == MEGA_STONE_NO_FIELD_MOVE)
            continue;

        if (MegaStone_FindPathRaw(startX, startY, stoneX, stoneY, startElevation, i))
        {
            s16 blockerX = objectEvent->currentCoords.x - MAP_OFFSET;
            s16 blockerY = objectEvent->currentCoords.y - MAP_OFFSET;

            sRuntime.blockerObjId = i;
            sRuntime.blockerLocalId = objectEvent->localId;
            sRuntime.fieldMove = fieldMove;
            sRuntime.pathLength = PathStopBeforeTile(sPath, sRuntime.pathLength, blockerX, blockerY);
            return TRUE;
        }
    }

    return FALSE;
}

static u8 FindActiveMegaStoneObjectAt(u8 index)
{
    struct MegaStonePosition *pos = &GetMegaStoneSave()->pos[index];
    u8 mapGroup = gSaveBlock1Ptr->location.mapGroup;
    u8 mapNum = gSaveBlock1Ptr->location.mapNum;
    u32 i;

    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *objectEvent = &gObjectEvents[i];
        if (!objectEvent->active)
            continue;
        if (objectEvent->localId < MEGA_STONE_LOCALID_FIRST || objectEvent->localId > MEGA_STONE_LOCALID_LAST)
            continue;
        if (objectEvent->mapGroup != mapGroup || objectEvent->mapNum != mapNum)
            continue;
        if (objectEvent->currentCoords.x - MAP_OFFSET == pos->x
         && objectEvent->currentCoords.y - MAP_OFFSET == pos->y)
            return i;
    }

    return OBJECT_EVENTS_COUNT;
}

static bool8 SpawnVisibleStoneObject(u8 index)
{
    struct MegaStoneSave *save = GetMegaStoneSave();
    struct MegaStonePosition *pos = &save->pos[index];
    u8 localId = 0;
    u8 elevation;
    u32 i;
    u8 objectEventId;

#if TESTING
    if (sTestMode)
        return FALSE;
#endif
    if (!MegaStoneBitsetGet(save->discovered, index) || MegaStoneBitsetGet(save->collected, index))
        return FALSE;
    if (pos->mapGroup != gSaveBlock1Ptr->location.mapGroup
     || pos->mapNum != gSaveBlock1Ptr->location.mapNum)
        return FALSE;
    if (!IsRawTileInBounds(pos->x, pos->y))
        return FALSE;

    if (FindActiveMegaStoneObjectAt(index) != OBJECT_EVENTS_COUNT)
        return TRUE;

    for (i = MEGA_STONE_LOCALID_FIRST; i <= MEGA_STONE_LOCALID_LAST; i++)
    {
        if (GetObjectEventIdByLocalId(i) == OBJECT_EVENTS_COUNT)
        {
            localId = i;
            break;
        }
    }
    if (localId == 0)
        return FALSE;

    elevation = MapGridGetElevationAt(pos->x + MAP_OFFSET, pos->y + MAP_OFFSET);
    if (elevation == ELEVATION_TRANSITION)
        elevation = ELEVATION_DEFAULT;

    objectEventId = SpawnSpecialObjectEventParameterized(
        OBJ_EVENT_GFX_ITEM_BALL,
        MOVEMENT_TYPE_LOOK_AROUND,
        localId,
        pos->x + MAP_OFFSET,
        pos->y + MAP_OFFSET,
        elevation);

    return objectEventId != OBJECT_EVENTS_COUNT;
}

static void RemoveVisibleStoneObject(u8 index)
{
    u8 objectEventId = FindActiveMegaStoneObjectAt(index);
    if (objectEventId != OBJECT_EVENTS_COUNT)
        RemoveObjectEvent(&gObjectEvents[objectEventId]);
}

static void MegaStone_SpawnVisibleStonesForCurrentMap(void)
{
    u32 i;

    for (i = 0; i < MEGA_STONE_COUNT; i++)
        SpawnVisibleStoneObject(i);
}

static void RemoveAllMegaStoneObjects(void)
{
    u32 i;

    for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
    {
        struct ObjectEvent *objectEvent = &gObjectEvents[i];
        if (!objectEvent->active)
            continue;
        if (objectEvent->localId == LOCALID_MEGA_STONE_MON
         || (objectEvent->localId >= MEGA_STONE_LOCALID_FIRST && objectEvent->localId <= MEGA_STONE_LOCALID_LAST))
        {
#if TESTING
            if (sTestMode)
            {
                objectEvent->active = FALSE;
                objectEvent->heldMovementActive = FALSE;
                objectEvent->movementActionId = MOVEMENT_ACTION_NONE;
                continue;
            }
#endif
            RemoveObjectEvent(objectEvent);
        }
    }
}

static void ResetInteractionRuntime(void)
{
    memset(&sRuntime, 0, sizeof(sRuntime));
    sRuntime.phase = MS_PHASE_IDLE;
    sRuntime.monObjId = MEGA_STONE_NO_OBJECT;
    sRuntime.blockerObjId = MEGA_STONE_NO_OBJECT;
    sRuntime.fieldMove = MEGA_STONE_NO_FIELD_MOVE;
}

static void RestorePlayerStepStateAfterInteraction(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    ObjectEventClearHeldMovementIfFinished(player);
    gPlayerAvatar.runningState = NOT_MOVING;
    gPlayerAvatar.tileTransitionState = T_NOT_MOVING;
}

static void ReleasePlayerControlLock(void)
{
    RestorePlayerStepStateAfterInteraction();
    if (ArePlayerFieldControlsLocked() && !ScriptContext_IsEnabled())
        UnlockPlayerFieldControls();
}

static bool8 IsInteractionActive(void)
{
    return sTaskActive
        || sRuntime.phase != MS_PHASE_IDLE
        || FindTaskIdByFunc(Task_MegaStoneInteraction) != TASK_NONE;
}

static bool8 MonHeldMovementFinished(struct ObjectEvent *objectEvent)
{
#if TESTING
    if (sTestMode)
        return TRUE;
#endif
    if (!objectEvent->active)
        return TRUE;

    if (ObjectEventIsHeldMovementActive(objectEvent))
    {
        ObjectEventClearHeldMovementIfFinished(objectEvent);
        if (ObjectEventIsHeldMovementActive(objectEvent))
            return FALSE;
    }
    return TRUE;
}

static void PlayMonHeldAction(struct ObjectEvent *mon, u8 action)
{
#if TESTING
    if (sTestMode)
    {
        MegaStone_TestRecordAction(action);
        return;
    }
#endif
    ObjectEventSetHeldMovement(mon, action);
}

static bool8 PlayerCaughtUp(const struct ObjectEvent *mon)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];
    s16 playerX = player->currentCoords.x - MAP_OFFSET;
    s16 playerY = player->currentCoords.y - MAP_OFFSET;

    if (mon->currentElevation != player->currentElevation)
        return FALSE;
    return AbsS16(playerX - sRuntime.destX) <= 1 && AbsS16(playerY - sRuntime.destY) <= 1;
}

static void RemoveMonObjectInPlace(u8 monObjId)
{
    if (monObjId >= OBJECT_EVENTS_COUNT)
        return;
    if (!gObjectEvents[monObjId].active || gObjectEvents[monObjId].localId != LOCALID_MEGA_STONE_MON)
        return;
#if TESTING
    if (sTestMode)
    {
        gObjectEvents[monObjId].active = FALSE;
        gObjectEvents[monObjId].heldMovementActive = FALSE;
        gObjectEvents[monObjId].movementActionId = MOVEMENT_ACTION_NONE;
        return;
    }
#endif
    RemoveObjectEvent(&gObjectEvents[monObjId]);
}

static u8 GetWalkActionForStep(s16 fromX, s16 fromY, s16 toX, s16 toY)
{
    if (toX > fromX)
        return MOVEMENT_ACTION_WALK_NORMAL_RIGHT;
    if (toX < fromX)
        return MOVEMENT_ACTION_WALK_NORMAL_LEFT;
    if (toY > fromY)
        return MOVEMENT_ACTION_WALK_NORMAL_DOWN;
    if (toY < fromY)
        return MOVEMENT_ACTION_WALK_NORMAL_UP;
    return MOVEMENT_ACTION_NONE;
}

static enum Direction GetDirectionForStep(s16 fromX, s16 fromY, s16 toX, s16 toY)
{
    if (toX > fromX)
        return DIR_EAST;
    if (toX < fromX)
        return DIR_WEST;
    if (toY > fromY)
        return DIR_SOUTH;
    return DIR_NORTH;
}

static bool8 IssueMonStep(struct ObjectEvent *mon, u16 packedTarget)
{
    s16 fromX = mon->currentCoords.x - MAP_OFFSET;
    s16 fromY = mon->currentCoords.y - MAP_OFFSET;
    s16 toX = packedTarget & 0xFF;
    s16 toY = packedTarget >> 8;
    u8 action = GetWalkActionForStep(fromX, fromY, toX, toY);

    if (action == MOVEMENT_ACTION_NONE || ObjectEventIsMovementOverridden(mon))
        return FALSE;

#if TESTING
    if (sTestMode)
    {
        MegaStone_TestRecordStep(toX, toY);
        mon->currentCoords.x = toX + MAP_OFFSET;
        mon->currentCoords.y = toY + MAP_OFFSET;
        sRuntime.movePending = TRUE;
        sRuntime.pendingX = toX;
        sRuntime.pendingY = toY;
        mon->facingDirection = GetDirectionForStep(fromX, fromY, toX, toY);
        return TRUE;
    }
#endif

    ObjectEventSetHeldMovement(mon, action);
    sRuntime.movePending = TRUE;
    sRuntime.pendingX = toX;
    sRuntime.pendingY = toY;
    return TRUE;
}

static bool8 VerifyPendingStep(struct ObjectEvent *mon)
{
    if (!sRuntime.movePending)
        return TRUE;
    if (mon->currentCoords.x - MAP_OFFSET != sRuntime.pendingX
     || mon->currentCoords.y - MAP_OFFSET != sRuntime.pendingY)
        return FALSE;
    sRuntime.movePending = FALSE;
    return TRUE;
}

static void BufferMonNickname(u8 slot)
{
    if (slot < PARTY_SIZE)
        GetMonData(&gParties[B_TRAINER_PLAYER][slot], MON_DATA_NICKNAME, gStringVar1);
}

static void LaunchScript(const u8 *script, u8 testMessage)
{
    sRuntime.scriptDone = FALSE;
#if TESTING
    if (sTestMode)
    {
        sRuntime.ownScriptActive = TRUE;
        MegaStone_TestRecordMessage(testMessage);
        return;
    }
#else
    (void)testMessage;
#endif
    sRuntime.ownScriptActive = TRUE;
    ScriptContext_SetupScript(script);
}

static void LaunchSenseMessage(void)
{
    BufferMonNickname(sRuntime.monSlot);
    LaunchScript(EventScript_MegaStone_Sense, MS_MSG_SENSE);
}

static void LaunchDiscoveredMessage(void)
{
    BufferMonNickname(sRuntime.monSlot);
    LaunchScript(EventScript_MegaStone_Discovered, MS_MSG_DISCOVERED);
}

static void LaunchBlockerPrompt(void)
{
    BufferMonNickname(sRuntime.monSlot);
    sRuntime.phase = MS_PHASE_WAIT_PROMPT;
    LaunchScript(EventScript_MegaStone_BlockerPrompt, MS_MSG_BLOCKER);
}

static void LaunchNoMeansMessage(void)
{
    sRuntime.phase = MS_PHASE_WAIT_NOMEANS;
    LaunchScript(EventScript_MegaStone_NoMeans, MS_MSG_NO_MEANS);
}

static void LaunchReturnPhase(u8 reason)
{
    sRuntime.returnReason = reason;
    sRuntime.returnIssued = FALSE;
    sRuntime.phase = MS_PHASE_RETURN;
}

static bool8 SpawnMonForInteraction(void)
{
    struct Pokemon *mon = &gParties[B_TRAINER_PLAYER][sRuntime.monSlot];
    enum Species species = GetMonData(mon, MON_DATA_SPECIES);
    u16 graphicsId;
    u8 objectEventId;

#if TESTING
    if (sTestMode)
    {
        u32 i;

        if (sRuntime.monObjId >= OBJECT_EVENTS_COUNT)
        {
            for (i = 0; i < OBJECT_EVENTS_COUNT; i++)
            {
                if (gObjectEvents[i].active && gObjectEvents[i].localId == LOCALID_MEGA_STONE_MON)
                {
                    sRuntime.monObjId = i;
                    return TRUE;
                }
            }
            return FALSE;
        }
        return gObjectEvents[sRuntime.monObjId].active != 0;
    }
#endif

    graphicsId = (u16)species + OBJ_EVENT_MON;
    if (GetMonData(mon, MON_DATA_IS_SHINY))
        graphicsId |= OBJ_EVENT_MON_SHINY;

    objectEventId = SpawnSpecialObjectEventParameterized(
        graphicsId,
        MOVEMENT_TYPE_FACE_DOWN,
        LOCALID_MEGA_STONE_MON,
        gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.x,
        gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.y,
        PlayerGetElevation());

    if (objectEventId == OBJECT_EVENTS_COUNT)
        return FALSE;

    sRuntime.monObjId = objectEventId;
    return TRUE;
}

static void LaunchFieldMoveScript(void)
{
    const u8 *script = NULL;
    s16 startX = gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.x - MAP_OFFSET;
    s16 startY = gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.y - MAP_OFFSET;
    struct MegaStonePosition *pos = &GetMegaStoneSave()->pos[sRuntime.stoneIndex];

    switch (sRuntime.fieldMove)
    {
    case FIELD_MOVE_CUT:
        script = EventScript_CutTree;
        break;
    case FIELD_MOVE_ROCK_SMASH:
        script = EventScript_RockSmash;
        break;
    case FIELD_MOVE_STRENGTH:
        script = EventScript_StrengthBoulder;
        break;
    default:
        break;
    }

    if (script == NULL)
    {
        LaunchNoMeansMessage();
        return;
    }

    if (sRuntime.blockerObjId >= OBJECT_EVENTS_COUNT
     || !gObjectEvents[sRuntime.blockerObjId].active
     || gObjectEvents[sRuntime.blockerObjId].mapGroup != gSaveBlock1Ptr->location.mapGroup
     || gObjectEvents[sRuntime.blockerObjId].mapNum != gSaveBlock1Ptr->location.mapNum)
    {
        LaunchNoMeansMessage();
        return;
    }

    if (!PartyCanUseFieldMove(sRuntime.fieldMove))
    {
        LaunchNoMeansMessage();
        return;
    }

    VarSet(VAR_LAST_TALKED, sRuntime.blockerLocalId);
    sRuntime.scriptDone = FALSE;
    sRuntime.ownScriptActive = TRUE;
    sRuntime.timer = 0;
    (void)startX;
    (void)startY;
    (void)pos;
    sRuntime.phase = MS_PHASE_WAIT_FIELDMOVE;
    ScriptContext_SetupScript(script);
}

static void FinishInteractionAndUnlock(u8 taskId)
{
    u8 activeTask = FindTaskIdByFunc(Task_MegaStoneInteraction);

    (void)taskId;
    RemoveMonObjectInPlace(sRuntime.monObjId);
    UpdateSuppressionAfterInteraction();
    ResetInteractionRuntime();
    if (activeTask != TASK_NONE)
        DestroyTask(activeTask);
    sTaskActive = FALSE;
    sTaskId = TASK_NONE;
    ReleasePlayerControlLock();
}

static void Task_MegaStoneInteraction(u8 taskId)
{
    struct ObjectEvent *mon = NULL;
    struct MegaStonePosition *pos;

    if (sRuntime.phase == MS_PHASE_IDLE)
    {
        FinishInteractionAndUnlock(taskId);
        return;
    }

    if (sRuntime.monObjId < OBJECT_EVENTS_COUNT)
        mon = &gObjectEvents[sRuntime.monObjId];
    pos = &GetMegaStoneSave()->pos[sRuntime.stoneIndex];

    if (sRuntime.phase != MS_PHASE_SENSE
     && sRuntime.phase != MS_PHASE_WAIT_PROMPT
     && sRuntime.phase != MS_PHASE_WAIT_NOMEANS
     && (mon == NULL || !mon->active || mon->localId != LOCALID_MEGA_STONE_MON))
    {
        FinishInteractionAndUnlock(taskId);
        return;
    }

    switch (sRuntime.phase)
    {
    case MS_PHASE_SENSE:
        if (!sRuntime.scriptIssued)
        {
            sRuntime.scriptIssued = TRUE;
            LaunchSenseMessage();
            return;
        }
        if (!sRuntime.scriptDone)
            return;
#if !TESTING
        if (ScriptContext_IsEnabled())
            return;
#endif
        if (!SpawnMonForInteraction())
        {
            FinishInteractionAndUnlock(taskId);
            return;
        }
        PlayMonHeldAction(&gObjectEvents[sRuntime.monObjId], MOVEMENT_ACTION_EXIT_POKEBALL);
        sRuntime.phase = MS_PHASE_EMERGE;
        return;

    case MS_PHASE_EMERGE:
        if (!MonHeldMovementFinished(mon))
            return;
        sRuntime.pathIndex = 1;
        sRuntime.movePending = FALSE;
        sRuntime.phase = MS_PHASE_APPROACH;
        return;

    case MS_PHASE_APPROACH:
        if (!MonHeldMovementFinished(mon))
            return;
        if (!VerifyPendingStep(mon))
        {
            FinishInteractionAndUnlock(taskId);
            return;
        }
        if (sRuntime.pathIndex < sRuntime.pathLength)
        {
            if (!IssueMonStep(mon, sPath[sRuntime.pathIndex]))
            {
                FinishInteractionAndUnlock(taskId);
                return;
            }
            sRuntime.pathIndex++;
            return;
        }
        // Reached the destination: stop in place and let the player catch up.
        sRuntime.movePending = FALSE;
        sRuntime.destX = mon->currentCoords.x - MAP_OFFSET;
        sRuntime.destY = mon->currentCoords.y - MAP_OFFSET;
        sRuntime.emoteIssued = FALSE;
        ReleasePlayerControlLock();
        sRuntime.phase = MS_PHASE_WAIT_PLAYER;
        return;

    case MS_PHASE_WAIT_PLAYER:
#if !TESTING
        if (ArePlayerFieldControlsLocked() || ScriptContext_IsEnabled())
            return;
#endif
        if (!PlayerCaughtUp(mon))
            return;
        LockPlayerFieldControls();
        if (sRuntime.blockerObjId != MEGA_STONE_NO_OBJECT)
        {
            LaunchBlockerPrompt();
            return;
        }
        sRuntime.emoteIssued = FALSE;
        sRuntime.phase = MS_PHASE_DISCOVERY_MSG;
        LaunchDiscoveredMessage();
        return;

    case MS_PHASE_DISCOVERY_MSG:
        if (!sRuntime.scriptDone)
            return;
#if !TESTING
        if (ScriptContext_IsEnabled())
            return;
#endif
        sRuntime.emoteIssued = FALSE;
        sRuntime.phase = MS_PHASE_REACT;
        return;

    case MS_PHASE_REACT:
        if (!sRuntime.emoteIssued)
        {
            s16 rawX = mon->currentCoords.x - MAP_OFFSET;
            s16 rawY = mon->currentCoords.y - MAP_OFFSET;
            enum Direction dir = GetDirectionForStep(rawX, rawY, pos->x, pos->y);
            SetObjectEventDirection(mon, dir);
            PlayMonHeldAction(mon, MegaStone_IsDiscovered(sRuntime.stoneIndex)
                ? MOVEMENT_ACTION_EMOTE_HEART
                : MOVEMENT_ACTION_EMOTE_EXCLAMATION_MARK);
            sRuntime.emoteIssued = TRUE;
            return;
        }
        if (!MonHeldMovementFinished(mon))
            return;
        LaunchReturnPhase(MS_RETURN_DISCOVER);
        return;

    case MS_PHASE_RETURN:
        if (!sRuntime.returnIssued)
        {
            PlayMonHeldAction(mon, MOVEMENT_ACTION_ENTER_POKEBALL);
            sRuntime.returnIssued = TRUE;
            return;
        }
        if (!MonHeldMovementFinished(mon))
            return;
        RemoveMonObjectInPlace(sRuntime.monObjId);
        if (sRuntime.returnReason == MS_RETURN_DISCOVER
         && !MegaStone_IsDiscovered(sRuntime.stoneIndex))
        {
            MegaStoneBitsetSet(GetMegaStoneSave()->discovered, sRuntime.stoneIndex, TRUE);
            SpawnVisibleStoneObject(sRuntime.stoneIndex);
        }
        FinishInteractionAndUnlock(taskId);
        return;

    case MS_PHASE_WAIT_PROMPT:
        if (!sRuntime.scriptDone || ArePlayerFieldControlsLocked())
            return;
        LockPlayerFieldControls();
        if (sRuntime.choice == 1) // YES: ignore and come back later
        {
            LaunchReturnPhase(MS_RETURN_CANCEL);
        }
        else if (!PartyCanUseFieldMove(sRuntime.fieldMove))
        {
            LaunchNoMeansMessage();
        }
        else
        {
            LaunchFieldMoveScript();
        }
        return;

    case MS_PHASE_WAIT_NOMEANS:
        if (!sRuntime.scriptDone || ArePlayerFieldControlsLocked())
            return;
        LockPlayerFieldControls();
        sRuntime.sadIssued = FALSE;
        sRuntime.phase = MS_PHASE_SAD;
        return;

    case MS_PHASE_SAD:
        if (!sRuntime.sadIssued)
        {
            PlayMonHeldAction(mon, MOVEMENT_ACTION_EMOTE_X);
            sRuntime.sadIssued = TRUE;
            return;
        }
        if (!MonHeldMovementFinished(mon))
            return;
        LaunchReturnPhase(MS_RETURN_CANCEL);
        return;

    case MS_PHASE_WAIT_FIELDMOVE:
        sRuntime.timer++;
        if (sRuntime.timer < 2)
            return;
        if (ScriptContext_IsEnabled() || ArePlayerFieldControlsLocked())
            return;
        sRuntime.ownScriptActive = FALSE;
        LockPlayerFieldControls();
        {
            s16 monX = mon->currentCoords.x - MAP_OFFSET;
            s16 monY = mon->currentCoords.y - MAP_OFFSET;
            u8 monElevation = PlayerGetElevation();

            sRuntime.blockerObjId = MEGA_STONE_NO_OBJECT;
            sRuntime.fieldMove = MEGA_STONE_NO_FIELD_MOVE;
            if (MegaStone_FindPathRaw(monX, monY, pos->x, pos->y, monElevation, -1)
             || FindFieldMoveBlocker(monX, monY, pos->x, pos->y, monElevation))
            {
                sRuntime.pathIndex = 1;
                sRuntime.movePending = FALSE;
                sRuntime.phase = MS_PHASE_APPROACH;
            }
            else
            {
                LaunchNoMeansMessage();
            }
        }
        return;

    default:
        FinishInteractionAndUnlock(taskId);
        return;
    }
}

static bool8 StartInteraction(u8 stoneIndex, u8 monSlot)
{
    struct MegaStonePosition *pos = &GetMegaStoneSave()->pos[stoneIndex];
    s16 playerX, playerY;
    u8 elevation;

    if (IsInteractionActive())
        return FALSE;

    playerX = gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.x - MAP_OFFSET;
    playerY = gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.y - MAP_OFFSET;
    elevation = PlayerGetElevation();

    ResetInteractionRuntime();
    sRuntime.stoneIndex = stoneIndex;
    sRuntime.monSlot = monSlot;

    if (!MegaStone_FindPathRaw(playerX, playerY, pos->x, pos->y, elevation, -1))
    {
        if (!FindFieldMoveBlocker(playerX, playerY, pos->x, pos->y, elevation))
        {
            ResetInteractionRuntime();
            return FALSE;
        }
    }

    sRuntime.phase = MS_PHASE_SENSE;
    sRuntime.scriptIssued = FALSE;
    sRuntime.scriptDone = FALSE;
    sTaskId = CreateTask(Task_MegaStoneInteraction, 0x50);
    sTaskActive = TRUE;
    LockPlayerFieldControls();
    return TRUE;
}

bool32 MegaStone_OnPlayerStep(void)
{
    u32 i;
    s16 playerX, playerY;
    u8 bestStone = MEGA_STONE_COUNT;
    u8 bestSlot = 0;
    u32 bestDistance = 0xFFFFFFFF;
    u8 mapGroup, mapNum;

    MegaStone_EnsureInit();

    if (IsInteractionActive())
        return FALSE;
    if (ScriptContext_IsEnabled() || ArePlayerFieldControlsLocked())
        return FALSE;
    if (!IsFieldMessageBoxHidden())
        return FALSE;

    MegaStone_SpawnVisibleStonesForCurrentMap();

    playerX = gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.x - MAP_OFFSET;
    playerY = gObjectEvents[gPlayerAvatar.objectEventId].currentCoords.y - MAP_OFFSET;
    mapGroup = gSaveBlock1Ptr->location.mapGroup;
    mapNum = gSaveBlock1Ptr->location.mapNum;

    if (sSuppressedStonePlusOne != 0)
    {
        if (sSuppressedMapGroup != mapGroup || sSuppressedMapNum != mapNum)
        {
            ClearInteractionSuppression();
        }
        else
        {
            struct MegaStonePosition *spos = &GetMegaStoneSave()->pos[sSuppressedStonePlusOne - 1];
            s32 sdx = playerX - spos->x;
            s32 sdy = playerY - spos->y;

            if ((u32)(sdx * sdx + sdy * sdy) > MEGA_STONE_DISCOVERY_RADIUS * MEGA_STONE_DISCOVERY_RADIUS)
                ClearInteractionSuppression();
        }
    }

    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        struct MegaStoneSave *save = GetMegaStoneSave();
        struct MegaStonePosition *pos = &save->pos[i];
        s32 dx, dy;
        u32 distance;
        u8 slot;

        if (sSuppressedStonePlusOne == i + 1)
            continue;
        if (MegaStoneBitsetGet(save->collected, i) || MegaStoneBitsetGet(save->discovered, i))
            continue;
        if (pos->mapGroup != mapGroup || pos->mapNum != mapNum)
            continue;

        dx = playerX - pos->x;
        dy = playerY - pos->y;
        distance = (u32)(dx * dx + dy * dy);
        if (distance > MEGA_STONE_DISCOVERY_RADIUS * MEGA_STONE_DISCOVERY_RADIUS)
            continue;

        if (!MegaStone_FindEligiblePartySlot(sMegaStoneDefs[i].item, &slot))
            continue;

        if (distance < bestDistance)
        {
            bestDistance = distance;
            bestStone = i;
            bestSlot = slot;
        }
    }

    if (bestStone == MEGA_STONE_COUNT)
        return FALSE;

    return StartInteraction(bestStone, bestSlot);
}

bool32 MegaStone_TryInteractFacing(s16 x, s16 y)
{
    struct MegaStoneSave *save;
    s16 rawX = x - MAP_OFFSET;
    s16 rawY = y - MAP_OFFSET;
    u8 mapGroup = gSaveBlock1Ptr->location.mapGroup;
    u8 mapNum = gSaveBlock1Ptr->location.mapNum;
    u32 i;

    MegaStone_EnsureInit();
    save = GetMegaStoneSave();

    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        struct MegaStonePosition *pos = &save->pos[i];
        if (!MegaStoneBitsetGet(save->discovered, i) || MegaStoneBitsetGet(save->collected, i))
            continue;
        if (pos->mapGroup != mapGroup || pos->mapNum != mapNum)
            continue;
        if (pos->x == rawX && pos->y == rawY)
        {
            gSpecialVar_0x8004 = i;
            ScriptContext_SetupScript(EventScript_MegaStone_Collect);
            return TRUE;
        }
    }

    return FALSE;
}

void MegaStone_AttemptCollect(void)
{
    struct MegaStoneSave *save;
    u8 index = gSpecialVar_0x8004;
    enum Item item;

    gSpecialVar_Result = FALSE;
    if (index >= MEGA_STONE_COUNT)
        return;

    MegaStone_EnsureInit();
    save = GetMegaStoneSave();

    if (!MegaStoneBitsetGet(save->discovered, index) || MegaStoneBitsetGet(save->collected, index))
        return;

    item = sMegaStoneDefs[index].item;
    if (!CheckBagHasSpace(item, 1))
        return;
    if (!AddBagItem(item, 1))
        return;

    MegaStoneBitsetSet(save->collected, index, TRUE);
    RemoveVisibleStoneObject(index);
    gSpecialVar_Result = TRUE;
}

void MegaStone_BufferCollectedItemName(void)
{
    u8 index = gSpecialVar_0x8004;
    if (index < MEGA_STONE_COUNT)
        CopyItemName(sMegaStoneDefs[index].item, gStringVar1);
}

void MegaStone_BlockerPromptResult(void)
{
    if (sRuntime.phase == MS_PHASE_WAIT_PROMPT)
        sRuntime.choice = gSpecialVar_0x8004;
}

void MegaStone_ScriptDone(void)
{
    if (sRuntime.phase != MS_PHASE_IDLE)
    {
        sRuntime.scriptDone = TRUE;
        sRuntime.ownScriptActive = FALSE;
    }
}

static void CancelInteractionForMapChange(void)
{
    bool32 wasActive = IsInteractionActive();
    u8 taskId = FindTaskIdByFunc(Task_MegaStoneInteraction);

    if (taskId != TASK_NONE)
        DestroyTask(taskId);
    sTaskActive = FALSE;
    sTaskId = TASK_NONE;
#if TESTING
    if (!sTestMode)
#endif
    {
        if (sRuntime.ownScriptActive && ScriptContext_IsEnabled())
            ScriptContext_Init();
        if (!IsFieldMessageBoxHidden())
            HideFieldMessageBox();
    }
    RemoveAllMegaStoneObjects();
    ClearInteractionSuppression();
    ResetInteractionRuntime();
    if (wasActive)
        ReleasePlayerControlLock();
}

void MegaStone_OnMapTransition(void)
{
    CancelInteractionForMapChange();
}

void MegaStone_OnMapLoad(void)
{
    if (IsInteractionActive()
     || (sTaskActive && FindTaskIdByFunc(Task_MegaStoneInteraction) == TASK_NONE))
        CancelInteractionForMapChange();
    ClearInteractionSuppression();
    MegaStone_EnsureInit();
    MegaStone_SpawnVisibleStonesForCurrentMap();
}

void MegaStone_DebugSetupBlockerTest(struct ScriptContext *ctx)
{
    struct MegaStoneSave *save;

    (void)ctx;
    MegaStone_EnsureInit();
    save = GetMegaStoneSave();

    save->pos[MEGA_STONE_IDX_AGGRONITE].mapGroup = MAP_GROUP(MAP_ROUTE116);
    save->pos[MEGA_STONE_IDX_AGGRONITE].mapNum = MAP_NUM(MAP_ROUTE116);
    save->pos[MEGA_STONE_IDX_AGGRONITE].x = 25;
    save->pos[MEGA_STONE_IDX_AGGRONITE].y = 5;

    MegaStoneBitsetSet(save->discovered, MEGA_STONE_IDX_AGGRONITE, FALSE);
    MegaStoneBitsetSet(save->collected, MEGA_STONE_IDX_AGGRONITE, FALSE);

    save->pos[MEGA_STONE_IDX_PIDGEOTITE].mapGroup = MAP_GROUP(MAP_PETALBURG_WOODS);
    save->pos[MEGA_STONE_IDX_PIDGEOTITE].mapNum = MAP_NUM(MAP_PETALBURG_WOODS);
    save->pos[MEGA_STONE_IDX_PIDGEOTITE].x = 20;
    save->pos[MEGA_STONE_IDX_PIDGEOTITE].y = 10;

    MegaStoneBitsetSet(save->discovered, MEGA_STONE_IDX_PIDGEOTITE, FALSE);
    MegaStoneBitsetSet(save->collected, MEGA_STONE_IDX_PIDGEOTITE, FALSE);
}

static bool8 FieldCallback_MegaStoneDebugFaceEast(void)
{
    struct ObjectEvent *player = &gObjectEvents[gPlayerAvatar.objectEventId];

    ObjectEventTurn(player, DIR_EAST);
    if (gFieldCallback != NULL)
        gFieldCallback();
    else
        FieldCB_DefaultWarpExit();
    return TRUE;
}

static void MegaStone_DebugSetupPetalburgPidgeotite(bool8 capable)
{
    struct MegaStoneSave *save;
    struct Pokemon mon;
    u8 slot = 0xFF;
    u32 i;

    MegaStone_EnsureInit();
    save = GetMegaStoneSave();

    save->pos[MEGA_STONE_IDX_PIDGEOTITE].mapGroup = MAP_GROUP(MAP_PETALBURG_WOODS);
    save->pos[MEGA_STONE_IDX_PIDGEOTITE].mapNum = MAP_NUM(MAP_PETALBURG_WOODS);
    save->pos[MEGA_STONE_IDX_PIDGEOTITE].x = 20;
    save->pos[MEGA_STONE_IDX_PIDGEOTITE].y = 10;
    MegaStoneBitsetSet(save->discovered, MEGA_STONE_IDX_PIDGEOTITE, FALSE);
    MegaStoneBitsetSet(save->collected, MEGA_STONE_IDX_PIDGEOTITE, FALSE);

    if (MegaStone_FindEligiblePartySlot(ITEM_PIDGEOTITE, &slot))
    {
        if (capable && !MonKnowsMove(&gParties[B_TRAINER_PLAYER][slot], MOVE_CUT))
            SetMonMoveSlot(&gParties[B_TRAINER_PLAYER][slot], MOVE_CUT, 0);
    }
    else
    {
        CreateMon(&mon, SPECIES_PIDGEOT, 30, 0, OTID_STRUCT_PLAYER_ID);
        GiveMonInitialMoveset(&mon);
        if (capable)
            SetMonMoveSlot(&mon, MOVE_CUT, 0);
        slot = PARTY_SIZE;
        for (i = 0; i < PARTY_SIZE; i++)
        {
            if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES) == SPECIES_NONE)
            {
                slot = i;
                break;
            }
        }
        if (slot == PARTY_SIZE)
            slot = PARTY_SIZE - 1;
        GiveScriptedMonToPlayer(&mon, slot);
    }

    gFieldCallback2 = FieldCallback_MegaStoneDebugFaceEast;
}

void MegaStone_DebugSetupPetalburgTest(struct ScriptContext *ctx)
{
    (void)ctx;
    MegaStone_DebugSetupPetalburgPidgeotite(TRUE);
}

void MegaStone_DebugSetupPetalburgNoCutTest(struct ScriptContext *ctx)
{
    (void)ctx;
    MegaStone_DebugSetupPetalburgPidgeotite(FALSE);
}

u16 MegaStone_DebugValidate(void)
{
    struct MegaStoneSave *save;
    u16 errors = 0;
    u32 i, j;

    MegaStone_EnsureInit();
    save = GetMegaStoneSave();

    if (save->magic != MEGA_STONE_SAVE_MAGIC || save->version != MEGA_STONE_SAVE_VERSION)
        errors++;

    for (i = 0; i < MEGA_STONE_COUNT; i++)
    {
        if (sMegaStoneDefs[i].item == ITEM_NONE)
            errors++;
        for (j = i + 1; j < MEGA_STONE_COUNT; j++)
        {
            if (sMegaStoneDefs[i].item == sMegaStoneDefs[j].item)
                errors++;
        }
    }

    return errors;
}
