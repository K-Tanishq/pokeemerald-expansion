#ifndef GUARD_PHASE_G_TEST_SUITE_H
#define GUARD_PHASE_G_TEST_SUITE_H

#include "gba/types.h"
#include "starter_ownership.h"
#include "constants/items.h"
#include "constants/phase_g_test_suite.h"

struct ScriptContext;

enum PhaseGTestSystem
{
    PHASE_G_SYSTEM_UNKNOWN = STARTER_SYSTEM_UNKNOWN,
    PHASE_G_SYSTEM_NEW_SINNOH = STARTER_SYSTEM_NEW_SINNOH,
    PHASE_G_SYSTEM_LEGACY_HOENN = STARTER_SYSTEM_LEGACY_HOENN,
};

enum PhaseGTestSpecial
{
    PHASE_G_SPECIAL_NONE,
    PHASE_G_SPECIAL_HELD_ITEM,
    PHASE_G_SPECIAL_PC_ITEM,
};

#define PHASE_G_RELIC_BAG_INFERNAPE (1 << 0)
#define PHASE_G_RELIC_BAG_TORTERRA  (1 << 1)
#define PHASE_G_RELIC_BAG_EMPOLEON  (1 << 2)

#define PHASE_G_OWNS_TURTWIG  (1 << (STARTER_LINE_TURTWIG - 1))
#define PHASE_G_OWNS_CHIMCHAR (1 << (STARTER_LINE_CHIMCHAR - 1))
#define PHASE_G_OWNS_PIPLUP   (1 << (STARTER_LINE_PIPLUP - 1))

struct PhaseGTestConfig
{
    const u8 *code;
    const u8 *label;
    const u8 *purpose;
    u8 system;
    u8 starter;
    u8 speciesLine;
    enum Item item;
    u8 bagRelicMask;
    u8 special;
    u8 expectedOwnedMask;
    enum StarterLine expectedOwnedLine;
    enum StarterLine expectedMapping;
    bool8 expectedSpeciesOwned;
    bool8 expectedMarker;
    bool8 expectedIsStarterInParty;
};

u32 PhaseGTestSuite_GetCount(void);
const struct PhaseGTestConfig *PhaseGTestSuite_GetConfig(u32 testId);
const u8 *PhaseGTestSuite_GetLastError(void);
bool32 PhaseGTestSuite_Apply(u32 testId);
void PhaseGTestSuite_ApplyFromScript(struct ScriptContext *ctx);

#endif // GUARD_PHASE_G_TEST_SUITE_H
