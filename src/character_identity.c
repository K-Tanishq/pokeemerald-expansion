#include "global.h"
#include "character_identity.h"
#include "constants/event_objects.h"

enum CharacterIdentity CharacterIdentity_GetPlayer(enum Gender playerGender)
{
    if (playerGender == MALE)
        return CHARACTER_RED;
    return CHARACTER_LEAF;
}

enum CharacterIdentity CharacterIdentity_GetRival(void)
{
    return CHARACTER_BLUE;
}

enum CharacterIdentity CharacterIdentity_GetThirdTrainer(enum Gender playerGender)
{
    if (playerGender == MALE)
        return CHARACTER_LEAF;
    return CHARACTER_RED;
}

u16 CharacterIdentity_GetNormalOverworldGfxId(enum CharacterIdentity identity)
{
    switch (identity)
    {
    case CHARACTER_RED:
        return OBJ_EVENT_GFX_RED;
    case CHARACTER_BLUE:
        return OBJ_EVENT_GFX_BLUE;
    case CHARACTER_LEAF:
        return OBJ_EVENT_GFX_LEAF;
    }

    return OBJ_EVENT_GFX_RED;
}
