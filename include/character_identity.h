#ifndef GUARD_CHARACTER_IDENTITY_H
#define GUARD_CHARACTER_IDENTITY_H

#include "global.h"

enum CharacterIdentity
{
    CHARACTER_RED = 0,
    CHARACTER_BLUE,
    CHARACTER_LEAF,
};

enum CharacterIdentity CharacterIdentity_GetPlayer(enum Gender playerGender);
enum CharacterIdentity CharacterIdentity_GetRival(void);
enum CharacterIdentity CharacterIdentity_GetThirdTrainer(enum Gender playerGender);
u16 CharacterIdentity_GetNormalOverworldGfxId(enum CharacterIdentity identity);

#endif // GUARD_CHARACTER_IDENTITY_H
