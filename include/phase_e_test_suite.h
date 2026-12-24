#ifndef GUARD_PHASE_E_TEST_SUITE_H
#define GUARD_PHASE_E_TEST_SUITE_H

#include "constants/phase_e_test_suite.h"

struct ScriptContext;

enum PhaseETestKind
{
    PHASE_E_KIND_CAMEO,
    PHASE_E_KIND_THIRD_BATTLE,
    PHASE_E_KIND_RIVAL,
    PHASE_E_KIND_MOTHER,
    PHASE_E_KIND_LEGACY,
};

enum PhaseETestArea
{
    PHASE_E_AREA_NONE,
    PHASE_E_AREA_BIRCHS_LAB,
    PHASE_E_AREA_ROUTE102,
    PHASE_E_AREA_RUSTBORO,
    PHASE_E_AREA_MAUVILLE,
    PHASE_E_AREA_LILYCOVE,
    PHASE_E_AREA_ROUTE103,
    PHASE_E_AREA_ROUTE110,
    PHASE_E_AREA_ROUTE119,
    PHASE_E_AREA_MAYS_HOUSE,
    PHASE_E_AREA_BRENDANS_HOUSE,
};

struct PhaseETestConfig
{
    u8 kind;
    u8 area;
    u8 gender;
    u8 starter;
    bool8 newSystem;
    u16 map;
    u8 x;
    u8 y;
    u8 facing;
};

u32 PhaseETestSuite_GetCount(void);
const struct PhaseETestConfig *PhaseETestSuite_GetConfig(u32 testId);
const u8 *PhaseETestSuite_GetLastError(void);
bool32 PhaseETestSuite_Apply(u32 testId);
void PhaseETestSuite_ApplyFromScript(struct ScriptContext *ctx);

#endif // GUARD_PHASE_E_TEST_SUITE_H
