#include "global.h"
#include "infernape_story.h"
#include "event_data.h"
#include "item.h"
#include "starter_ownership.h"
#include "constants/flags.h"
#include "constants/items.h"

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

void InfernapeStory_GetOwnerSpecial(void)
{
    gSpecialVar_Result = InfernapeStory_GetOwner();
}

void InfernapeStory_AwardRelicSpecial(void)
{
    gSpecialVar_Result = InfernapeStory_AwardRelic();
}
