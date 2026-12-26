#ifndef GUARD_INFERNAPE_STORY_H
#define GUARD_INFERNAPE_STORY_H

#include "global.h"
#include "constants/infernape_story.h"

#define INFERNAPE_PARTY_SLOT_NONE 0xFF

// Who owns the Chimchar evolutionary line on this save.
u16 InfernapeStory_GetOwner(void);
// Gives the relic to the player, or records that the owning NPC keeps it.
// Returns TRUE on success, FALSE when the player Bag has no space or the owner is invalid.
bool32 InfernapeStory_AwardRelic(void);
// Script specials: result is INFERNAPE_OWNER_* or TRUE/FALSE.
void InfernapeStory_GetOwnerSpecial(void);
void InfernapeStory_AwardRelicSpecial(void);
void InfernapeStory_HasPlayerInfernapeSpecial(void);
void InfernapeStory_ArmDuelBattleSpecial(void);
void InfernapeStory_ClearPlayerPartySpecial(void);

// Returns the party slot of the player's living Infernape, or INFERNAPE_PARTY_SLOT_NONE.
u8 InfernapeStory_GetPlayerInfernapeSlot(void);
// Consumes a pending duel request and returns TRUE only for the Rillaboom duel.
bool32 InfernapeStory_ConsumeDuelBattleFlag(u16 opponentA);

#endif // GUARD_INFERNAPE_STORY_H
