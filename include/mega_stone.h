#ifndef GUARD_MEGA_STONE_H
#define GUARD_MEGA_STONE_H

#include "global.h"
#include "constants/items.h"
#include "constants/mega_stones.h"

#define MEGA_STONE_SAVE_MAGIC 0x4D535431 // "MST1"
#define MEGA_STONE_SAVE_VERSION 1

struct MegaStonePosition
{
    u8 mapGroup;
    u8 mapNum;
    u8 x;
    u8 y;
};

struct MegaStoneSave
{
    u32 magic;
    u8 version;
    u8 discovered[MEGA_STONE_BITSET_BYTES];
    u8 collected[MEGA_STONE_BITSET_BYTES];
    struct MegaStonePosition pos[MEGA_STONE_COUNT];
};

struct MegaStoneDef
{
    enum Item item;
    u8 placementMode;
    u8 fixedMapGroup;
    u8 fixedMapNum;
    u8 fixedX;
    u8 fixedY;
};

struct MegaStoneCandidate
{
    u16 mapId;
    u8 x;
    u8 y;
};

void MegaStone_InitNewGame(void);
void MegaStone_EnsureInit(void);
void MegaStone_OnMapTransition(void);
void MegaStone_OnMapLoad(void);
bool32 MegaStone_OnPlayerStep(void);
bool32 MegaStone_TryInteractFacing(s16 x, s16 y);

bool32 MegaStone_IsInteractionActive(void);
#if TESTING
#define MEGA_STONE_TEST_PHASE_IDLE 0
#define MEGA_STONE_TEST_PHASE_SENSE 1
#define MEGA_STONE_TEST_PHASE_EMERGE 2
#define MEGA_STONE_TEST_PHASE_APPROACH 3
#define MEGA_STONE_TEST_PHASE_WAIT_PLAYER 4
#define MEGA_STONE_TEST_PHASE_DISCOVERY_MSG 5
#define MEGA_STONE_TEST_PHASE_REACT 6
#define MEGA_STONE_TEST_PHASE_RETURN 7
#define MEGA_STONE_TEST_PHASE_SAD 8
#define MEGA_STONE_TEST_PHASE_WAIT_PROMPT 9
#define MEGA_STONE_TEST_PHASE_WAIT_NOMEANS 10
#define MEGA_STONE_TEST_PHASE_WAIT_FIELDMOVE 11
#define MEGA_STONE_TEST_MSG_SENSE 1
#define MEGA_STONE_TEST_MSG_DISCOVERED 2
#define MEGA_STONE_TEST_MSG_BLOCKER 3
#define MEGA_STONE_TEST_MSG_NO_MEANS 4
void MegaStone_TestSetInteractionPhase(u8 phase);
void MegaStone_TestFinishInteraction(void);
void MegaStone_TestEnableMode(bool8 enable);
void MegaStone_TestSetupInteraction(u8 phase, u8 stoneIndex, u8 monSlot, u8 monObjId, u8 blockerObjId, u8 fieldMove);
void MegaStone_TestSetPath(const u16 *path, s16 length);
void MegaStone_TestRunTaskFrame(void);
s16 MegaStone_TestPathStopBeforeTile(const u16 *path, s16 length, s16 tileX, s16 tileY);
u8 MegaStone_TestGetPhase(void);
s16 MegaStone_TestGetPathIndex(void);
s16 MegaStone_TestGetPathLength(void);
u8 MegaStone_TestGetIssuedStepCount(void);
u16 MegaStone_TestGetIssuedStep(u8 index);
u8 MegaStone_TestGetIssuedActionCount(void);
u8 MegaStone_TestGetIssuedAction(u8 index);
u8 MegaStone_TestGetMessageCount(void);
u8 MegaStone_TestGetMessage(u8 index);
u8 MegaStone_TestGetMonObjId(void);
bool32 MegaStone_TestHasTask(void);
#endif

bool32 MegaStone_CanSpeciesUseStone(enum Species species, enum Item item);
bool32 MegaStone_FindEligiblePartySlot(enum Item item, u8 *slotOut);
bool32 MegaStone_IsDiscovered(u8 index);
bool32 MegaStone_IsCollected(u8 index);
u16 MegaStone_GetDiscoveredCount(void);
u16 MegaStone_GetCollectedCount(void);
u16 MegaStone_DebugValidate(void);

void MegaStone_AttemptCollect(void);
void MegaStone_BufferCollectedItemName(void);
void MegaStone_BlockerPromptResult(void);
void MegaStone_ScriptDone(void);

#endif // GUARD_MEGA_STONE_H
