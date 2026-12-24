#ifndef GUARD_INFERNAPE_STORY_H
#define GUARD_INFERNAPE_STORY_H

#include "global.h"
#include "constants/infernape_story.h"

// Who owns the Chimchar evolutionary line on this save.
u16 InfernapeStory_GetOwner(void);
// Gives the relic to the player, or records that the owning NPC keeps it.
// Returns TRUE on success, FALSE when the player Bag has no space or the owner is invalid.
bool32 InfernapeStory_AwardRelic(void);
// Script specials: result is INFERNAPE_OWNER_* or TRUE/FALSE.
void InfernapeStory_GetOwnerSpecial(void);
void InfernapeStory_AwardRelicSpecial(void);

#endif // GUARD_INFERNAPE_STORY_H
