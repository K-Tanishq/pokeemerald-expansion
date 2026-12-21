#ifndef GUARD_THIRD_TRAINER_H
#define GUARD_THIRD_TRAINER_H

#include "global.h"
#include "constants/species.h"

u16 ThirdTrainer_GetOverworldGfxId(void);
u16 ThirdTrainer_GetBattleTrainerId(void);
enum Species ThirdTrainer_GetCounterStarterSpecies(void);
void ThirdTrainer_SetupCameo(void);
void ThirdTrainer_SetupBattle(void);

#endif // GUARD_THIRD_TRAINER_H
