#include "global.h"
#include "infernape_story.h"
#include "event_data.h"
#include "item.h"
#include "pokemon.h"
#include "starter_ownership.h"
#include "constants/flags.h"
#include "constants/items.h"
#include "constants/opponents.h"
#include "constants/species.h"

static bool32 sInfernapeDuelBattleRequested = FALSE;

u16 InfernapeStory_GetOwner(void)
{
    if (!StarterOwnership_IsNewSystem())
        return INFERNAPE_OWNER_NONE;

    switch (StarterOwnership_GetOwnedLine())
    {
    case STARTER_LINE_CHIMCHAR:
        return INFERNAPE_OWNER_PLAYER;
    case STARTER_LINE_TURTWIG:
        return INFERNAPE_OWNER_BLUE;
    case STARTER_LINE_PIPLUP:
        return INFERNAPE_OWNER_THIRD;
    default:
        return INFERNAPE_OWNER_NONE;
    }
}

bool32 InfernapeStory_AwardRelic(void)
{
    u16 owner = InfernapeStory_GetOwner();

    if (owner == INFERNAPE_OWNER_PLAYER)
    {
        if (!CheckBagHasSpace(ITEM_INFERNAPE_RELIC, 1))
            return FALSE;
        return AddBagItem(ITEM_INFERNAPE_RELIC, 1);
    }

    if (owner == INFERNAPE_OWNER_BLUE || owner == INFERNAPE_OWNER_THIRD)
    {
        FlagSet(FLAG_INFERNAPE_RELIC_KEPT_BY_NPC);
        return TRUE;
    }

    return FALSE;
}

u8 InfernapeStory_GetPlayerInfernapeSlot(void)
{
    for (u8 i = 0; i < PARTY_SIZE; i++)
    {
        if (GetMonData(&gParties[B_TRAINER_PLAYER][i], MON_DATA_SPECIES, NULL) == SPECIES_INFERNAPE
         && IsMonValidAndAliveForBattle(&gParties[B_TRAINER_PLAYER][i]))
            return i;
    }
    return INFERNAPE_PARTY_SLOT_NONE;
}

void InfernapeStory_GetOwnerSpecial(void)
{
    gSpecialVar_Result = InfernapeStory_GetOwner();
}

void InfernapeStory_AwardRelicSpecial(void)
{
    gSpecialVar_Result = InfernapeStory_AwardRelic();
}

void InfernapeStory_HasPlayerInfernapeSpecial(void)
{
    gSpecialVar_Result = (InfernapeStory_GetPlayerInfernapeSlot() != INFERNAPE_PARTY_SLOT_NONE);
}

void InfernapeStory_ArmDuelBattleSpecial(void)
{
    sInfernapeDuelBattleRequested = TRUE;
}

bool32 InfernapeStory_ConsumeDuelBattleFlag(u16 opponentA)
{
    bool32 requested = sInfernapeDuelBattleRequested && opponentA == TRAINER_RILLABOOM;

    sInfernapeDuelBattleRequested = FALSE;
    return requested;
}

void InfernapeStory_ClearPlayerPartySpecial(void)
{
    ZeroPlayerPartyMons();
    gSpecialVar_Result = TRUE;
}
