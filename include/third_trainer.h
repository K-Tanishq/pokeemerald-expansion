#ifndef GUARD_THIRD_TRAINER_H
#define GUARD_THIRD_TRAINER_H

#include "global.h"
#include "constants/species.h"

u16 ThirdTrainer_GetOverworldGfxId(void);
bool32 ThirdTrainer_IsHouseSceneNewSystem(void);
void ThirdTrainer_GetHouseSceneMode(void);
u16 ThirdTrainer_GetHouseChildGfxId(void);
u16 ThirdTrainer_GetBattleTrainerId(void);
enum Species ThirdTrainer_GetCounterStarterSpecies(void);
void ThirdTrainer_SetupCameo(void);
void ThirdTrainer_SetupBattle(void);
void ThirdTrainer_SetupHouseChild(void);

#endif // GUARD_THIRD_TRAINER_H
