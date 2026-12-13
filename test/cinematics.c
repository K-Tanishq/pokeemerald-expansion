#include "global.h"
#include "test/test.h"
#include "test/overworld_script.h"
#include "event_data.h"
#include "script.h"
#include "constants/flags.h"

extern const u8 LittlerootTown_EventScript_CinematicPrototype[];
extern const u8 LittlerootTown_EventScript_ResetCinematicPrototype[];
extern const u8 Debug_EventScript_StoryResetCinematic[];

TEST("Cinematics: prototype flags are distinct and persist in SaveBlock1")
{
    FlagClear(FLAG_CINEMATIC_PROTOTYPE_DONE);
    FlagClear(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON);

    EXPECT(!FlagGet(FLAG_CINEMATIC_PROTOTYPE_DONE));
    EXPECT(!FlagGet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON));

    FlagSet(FLAG_CINEMATIC_PROTOTYPE_DONE);
    EXPECT(FlagGet(FLAG_CINEMATIC_PROTOTYPE_DONE));
    EXPECT(!FlagGet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON));

    FlagSet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON);
    EXPECT(FlagGet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON));
    EXPECT(FlagGet(FLAG_CINEMATIC_PROTOTYPE_DONE));

    FlagClear(FLAG_CINEMATIC_PROTOTYPE_DONE);
    EXPECT(!FlagGet(FLAG_CINEMATIC_PROTOTYPE_DONE));
    EXPECT(FlagGet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON));
}

TEST("Cinematics: prototype and debug reset scripts have persistent effects")
{
    EXPECT(!Script_HasNoEffect(LittlerootTown_EventScript_CinematicPrototype));
    EXPECT(!Script_HasNoEffect(Debug_EventScript_StoryResetCinematic));
}

TEST("Cinematics: sequence gate runs once and the reset subroutine re-arms it")
{
    FlagClear(FLAG_CINEMATIC_PROTOTYPE_DONE);
    FlagSet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON);

    const u8 *gateScript = OVERWORLD_SCRIPT(
        setvar VAR_RESULT, 0;
        goto_if_set FLAG_CINEMATIC_PROTOTYPE_DONE, AlreadyDone;
        setvar VAR_RESULT, 1;
        setflag FLAG_CINEMATIC_PROTOTYPE_DONE;
      AlreadyDone:
        end;
    );

    RunScriptImmediately(gateScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 1);
    EXPECT(FlagGet(FLAG_CINEMATIC_PROTOTYPE_DONE));

    // Second invocation must not re-run the gated sequence.
    RunScriptImmediately(gateScript);
    EXPECT_EQ(VarGet(VAR_RESULT), 0);

    // The shared reset subroutine clears completion and re-hides the actor.
    RunScriptImmediately(LittlerootTown_EventScript_ResetCinematicPrototype);
    EXPECT(!FlagGet(FLAG_CINEMATIC_PROTOTYPE_DONE));
    EXPECT(FlagGet(FLAG_HIDE_LITTLEROOT_PROTOTYPE_MON));
}
