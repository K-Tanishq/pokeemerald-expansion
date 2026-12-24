#include "global.h"
#include "third_trainer.h"
#include "character_identity.h"
#include "event_data.h"
#include "load_save.h"
#include "pokemon.h"
#include "starter_ownership.h"
#include "constants/event_objects.h"
#include "constants/flags.h"
#include "constants/opponents.h"
#include "constants/species.h"
#include "constants/vars.h"

u16 ThirdTrainer_GetOverworldGfxId(void)
{
    enum CharacterIdentity identity = CharacterIdentity_GetThirdTrainer(gSaveBlock2Ptr->playerGender);
    return CharacterIdentity_GetNormalOverworldGfxId(identity);
}

bool32 ThirdTrainer_IsHouseSceneNewSystem(void)
{
    if (StarterOwnership_IsNewSystem())
        return TRUE;

    // The Littleroot house intro plays before the starter is chosen, so the
    // new-system marker is not set yet. Legacy saves already own a POKéMON.
    if (FlagGet(FLAG_SYS_POKEMON_GET) || CalculatePlayerPartyCount() != 0)
        return FALSE;

    return TRUE;
}

void ThirdTrainer_GetHouseSceneMode(void)
{
    gSpecialVar_Result = ThirdTrainer_IsHouseSceneNewSystem();
}

u16 ThirdTrainer_GetHouseChildGfxId(void)
{
    if (ThirdTrainer_IsHouseSceneNewSystem())
        return ThirdTrainer_GetOverworldGfxId();

    return (gSaveBlock2Ptr->playerGender == MALE) ? OBJ_EVENT_GFX_MAY_NORMAL : OBJ_EVENT_GFX_BRENDAN_NORMAL;
}

enum Species ThirdTrainer_GetCounterStarterSpecies(void)
{
    switch (StarterOwnership_GetOwnedLine())
    {
    case STARTER_LINE_TURTWIG:
        return SPECIES_PIPLUP;
    case STARTER_LINE_CHIMCHAR:
        return SPECIES_TURTWIG;
    case STARTER_LINE_PIPLUP:
        return SPECIES_CHIMCHAR;
    default:
        return SPECIES_NONE;
    }
}

u16 ThirdTrainer_GetBattleTrainerId(void)
{
    bool32 femalePlayer = (gSaveBlock2Ptr->playerGender == FEMALE);
    u16 trainerId;

    switch (StarterOwnership_GetOwnedLine())
    {
    case STARTER_LINE_TURTWIG:
        trainerId = femalePlayer ? TRAINER_THIRD_TRAINER_FEMALE_TURTWIG : TRAINER_THIRD_TRAINER_MALE_TURTWIG;
        break;
    case STARTER_LINE_CHIMCHAR:
        trainerId = femalePlayer ? TRAINER_THIRD_TRAINER_FEMALE_CHIMCHAR : TRAINER_THIRD_TRAINER_MALE_CHIMCHAR;
        break;
    case STARTER_LINE_PIPLUP:
        trainerId = femalePlayer ? TRAINER_THIRD_TRAINER_FEMALE_PIPLUP : TRAINER_THIRD_TRAINER_MALE_PIPLUP;
        break;
    default:
        trainerId = TRAINER_NONE;
        break;
    }

    gSpecialVar_Result = trainerId;
    return trainerId;
}

#if IS_FRLG
void ThirdTrainer_SetupCameo(void)
{
}

void ThirdTrainer_SetupBattle(void)
{
}

void ThirdTrainer_SetupHouseChild(void)
{
}
#else
void ThirdTrainer_SetupCameo(void)
{
    VarSet(VAR_OBJ_GFX_ID_1, ThirdTrainer_GetOverworldGfxId());
    if (StarterOwnership_IsNewSystem())
        FlagClear(FLAG_HIDE_THIRD_TRAINER_CAMEO);
    else
        FlagSet(FLAG_HIDE_THIRD_TRAINER_CAMEO);
}

void ThirdTrainer_SetupBattle(void)
{
    VarSet(VAR_OBJ_GFX_ID_1, ThirdTrainer_GetOverworldGfxId());
    // A new-system save starts with the flag clear. After defeat the post-battle script sets
    // it, so a later map load must not clear it. Legacy saves always hide this NPC.
    if (!StarterOwnership_IsNewSystem())
        FlagSet(FLAG_HIDE_THIRD_TRAINER_BATTLE);
}

void ThirdTrainer_SetupHouseChild(void)
{
    VarSet(VAR_OBJ_GFX_ID_F, ThirdTrainer_GetHouseChildGfxId());
}
#endif
