#include <string.h>

#include "global.h"
#include "battle_partner.h"
#include "character_identity.h"
#include "data.h"
#include "event_object_movement.h"
#include "field_player_avatar.h"
#include "pokemon.h"
#include "sprite.h"
#include "string_util.h"
#include "trainer.h"
#include "test/test.h"
#include "constants/battle_partner.h"
#include "constants/event_objects.h"
#include "constants/trainers.h"

static void ExpectGraphicsInfo(u16 graphicsId)
{
    const struct ObjectEventGraphicsInfo *info = GetObjectEventGraphicsInfo(graphicsId);

    EXPECT_NE((u32)info, 0);
    EXPECT_NE((u32)info->images, 0);
    EXPECT_NE((u32)info->anims, 0);
}

TEST("Character identity: player gender selects Red or Leaf")
{
    EXPECT_EQ(CharacterIdentity_GetPlayer(MALE), CHARACTER_RED);
    EXPECT_EQ(CharacterIdentity_GetPlayer(FEMALE), CHARACTER_LEAF);
    EXPECT_EQ(CharacterIdentity_GetNormalOverworldGfxId(CHARACTER_RED), OBJ_EVENT_GFX_RED);
    EXPECT_EQ(CharacterIdentity_GetNormalOverworldGfxId(CHARACTER_LEAF), OBJ_EVENT_GFX_LEAF);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_NORMAL, MALE), OBJ_EVENT_GFX_RED_NORMAL);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_NORMAL, FEMALE), OBJ_EVENT_GFX_GREEN_NORMAL);
    EXPECT_EQ(GetPlayerAvatarGenderByGraphicsId(OBJ_EVENT_GFX_RED_NORMAL), MALE);
    EXPECT_EQ(GetPlayerAvatarGenderByGraphicsId(OBJ_EVENT_GFX_GREEN_NORMAL), FEMALE);
    EXPECT_EQ(GetPlayerTrainerPic(MALE, VERSION_EMERALD), TRAINER_PIC_RED);
    EXPECT_EQ(GetPlayerTrainerPic(FEMALE, VERSION_EMERALD), TRAINER_PIC_LEAF);
    EXPECT_EQ(GetPlayerTrainerPic(MALE, VERSION_FIRE_RED), TRAINER_PIC_RED);
    EXPECT_EQ(GetPlayerTrainerPic(FEMALE, VERSION_FIRE_RED), TRAINER_PIC_LEAF);
    EXPECT_EQ(PlayerGenderToFrontTrainerPicId(MALE), TRAINER_PIC_RED);
    EXPECT_EQ(PlayerGenderToFrontTrainerPicId(FEMALE), TRAINER_PIC_LEAF);
}

TEST("Character identity: Red and Leaf state mappings and safe fallbacks")
{
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_NORMAL, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_MACH_BIKE, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_ACRO_BIKE, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_SURFING, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_UNDERWATER, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FIELD_MOVE, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FISHING, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_WATERING, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_VSSEEKER, MALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_NORMAL, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_MACH_BIKE, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_ACRO_BIKE, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_SURFING, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_UNDERWATER, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FIELD_MOVE, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FISHING, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_WATERING, FEMALE));
    ExpectGraphicsInfo(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_VSSEEKER, FEMALE));

    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_MACH_BIKE, MALE), OBJ_EVENT_GFX_RED_BIKE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_ACRO_BIKE, MALE), OBJ_EVENT_GFX_BRENDAN_ACRO_BIKE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_SURFING, MALE), OBJ_EVENT_GFX_RED_SURF);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_UNDERWATER, MALE), OBJ_EVENT_GFX_BRENDAN_UNDERWATER);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FIELD_MOVE, MALE), OBJ_EVENT_GFX_RED_FIELD_MOVE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FISHING, MALE), OBJ_EVENT_GFX_RED_FISH);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_WATERING, MALE), OBJ_EVENT_GFX_BRENDAN_WATERING);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_VSSEEKER, MALE), OBJ_EVENT_GFX_RED_VS_SEEKER);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_MACH_BIKE, FEMALE), OBJ_EVENT_GFX_GREEN_BIKE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_ACRO_BIKE, FEMALE), OBJ_EVENT_GFX_MAY_ACRO_BIKE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_SURFING, FEMALE), OBJ_EVENT_GFX_GREEN_SURF);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_UNDERWATER, FEMALE), OBJ_EVENT_GFX_MAY_UNDERWATER);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FIELD_MOVE, FEMALE), OBJ_EVENT_GFX_GREEN_FIELD_MOVE);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FISHING, FEMALE), OBJ_EVENT_GFX_GREEN_FISH);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_WATERING, FEMALE), OBJ_EVENT_GFX_MAY_WATERING);
    EXPECT_EQ(GetPlayerAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_VSSEEKER, FEMALE), OBJ_EVENT_GFX_GREEN_VS_SEEKER);
    EXPECT_EQ(GetPlayerAvatarGenderByGraphicsId(OBJ_EVENT_GFX_MAY_ACRO_BIKE), FEMALE);
    EXPECT_EQ(GetPlayerAvatarGenderByGraphicsId(OBJ_EVENT_GFX_BRENDAN_UNDERWATER), MALE);

    const struct ObjectEventGraphicsInfo *redInfo = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_RED_NORMAL);
    const struct ObjectEventGraphicsInfo *greenInfo = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_GREEN_NORMAL);
    const struct ObjectEventGraphicsInfo *brendanInfo = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_BRENDAN_NORMAL);
    const struct ObjectEventGraphicsInfo *mayInfo = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_MAY_NORMAL);

    EXPECT_EQ(redInfo->paletteTag, OBJ_EVENT_PAL_TAG_PLAYER_RED);
    EXPECT_EQ(redInfo->reflectionPaletteTag, OBJ_EVENT_PAL_TAG_BRIDGE_REFLECTION);
    EXPECT_EQ((u32)redInfo->paletteSlot, PALSLOT_PLAYER);
    EXPECT_EQ(greenInfo->paletteTag, OBJ_EVENT_PAL_TAG_PLAYER_GREEN);
    EXPECT_EQ(greenInfo->reflectionPaletteTag, OBJ_EVENT_PAL_TAG_BRIDGE_REFLECTION);
    EXPECT_EQ((u32)greenInfo->paletteSlot, PALSLOT_PLAYER);
    EXPECT_NE((u32)redInfo->anims, (u32)brendanInfo->anims);
    EXPECT_NE((u32)greenInfo->anims, (u32)mayInfo->anims);
    EXPECT_EQ((u32)redInfo->anims, (u32)greenInfo->anims);
    EXPECT_NE((u32)redInfo->anims[ANIM_RUN_SOUTH], 0);
    EXPECT_NE((u32)redInfo->anims[ANIM_RUN_NORTH], 0);
    EXPECT_NE((u32)redInfo->anims[ANIM_RUN_WEST], 0);
    EXPECT_NE((u32)redInfo->anims[ANIM_RUN_EAST], 0);
    EXPECT_NE((u32)greenInfo->anims[ANIM_RUN_SOUTH], 0);
    EXPECT_NE((u32)greenInfo->anims[ANIM_RUN_NORTH], 0);
    EXPECT_NE((u32)greenInfo->anims[ANIM_RUN_WEST], 0);
    EXPECT_NE((u32)greenInfo->anims[ANIM_RUN_EAST], 0);
}

TEST("Character identity: rival is always Blue with safe special-movement fallbacks")
{
#if IS_FRLG
    u8 originalRivalName[PLAYER_NAME_LENGTH + 1];

    StringCopy(originalRivalName, gSaveBlock1Ptr->rivalName);
    gSaveBlock1Ptr->rivalName[0] = 'R';
    gSaveBlock1Ptr->rivalName[1] = 0xFF;
#endif

    EXPECT_EQ(CharacterIdentity_GetRival(), CHARACTER_BLUE);
    EXPECT_EQ(CharacterIdentity_GetNormalOverworldGfxId(CHARACTER_BLUE), OBJ_EVENT_GFX_BLUE);

    for (u32 state = 0; state <= PLAYER_AVATAR_STATE_VSSEEKER; state++)
    {
        u16 maleGfxId = GetRivalAvatarGraphicsIdByStateIdAndGender(state, MALE);
        u16 femaleGfxId = GetRivalAvatarGraphicsIdByStateIdAndGender(state, FEMALE);

        EXPECT_EQ(maleGfxId, femaleGfxId);
        ExpectGraphicsInfo(maleGfxId);
    }

    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_NORMAL, MALE), OBJ_EVENT_GFX_BLUE);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_NORMAL, FEMALE), OBJ_EVENT_GFX_BLUE);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_MACH_BIKE, MALE), OBJ_EVENT_GFX_RIVAL_BRENDAN_MACH_BIKE);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_ACRO_BIKE, MALE), OBJ_EVENT_GFX_RIVAL_BRENDAN_ACRO_BIKE);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_SURFING, MALE), OBJ_EVENT_GFX_RIVAL_BRENDAN_SURFING);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_UNDERWATER, MALE), OBJ_EVENT_GFX_BRENDAN_UNDERWATER);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FIELD_MOVE, MALE), OBJ_EVENT_GFX_RIVAL_BRENDAN_FIELD_MOVE);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_FISHING, MALE), OBJ_EVENT_GFX_BRENDAN_FISHING);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_WATERING, MALE), OBJ_EVENT_GFX_BRENDAN_WATERING);
    EXPECT_EQ(GetRivalAvatarGraphicsIdByStateIdAndGender(PLAYER_AVATAR_STATE_VSSEEKER, MALE), OBJ_EVENT_GFX_RIVAL_BRENDAN_FIELD_MOVE);

    const struct ObjectEventGraphicsInfo *blueInfo = GetObjectEventGraphicsInfo(OBJ_EVENT_GFX_BLUE);
    EXPECT_EQ(blueInfo->paletteTag, OBJ_EVENT_PAL_TAG_NPC_GREEN);
    EXPECT_EQ((u32)blueInfo->paletteSlot, PALSLOT_NPC_3);
    EXPECT_NE((u32)blueInfo->reflectionPaletteTag, OBJ_EVENT_PAL_TAG_PLAYER_RED_REFLECTION);
#if IS_FRLG
    EXPECT_EQ(gSaveBlock1Ptr->rivalName[0], 'R');
    EXPECT_EQ(gSaveBlock1Ptr->rivalName[1], 0xFF);
    StringCopy(gSaveBlock1Ptr->rivalName, originalRivalName);
#endif
}

TEST("Character identity: third trainer is opposite gender")
{
    EXPECT_EQ(CharacterIdentity_GetThirdTrainer(MALE), CHARACTER_LEAF);
    EXPECT_EQ(CharacterIdentity_GetThirdTrainer(FEMALE), CHARACTER_RED);
    EXPECT_EQ(CharacterIdentity_GetNormalOverworldGfxId(CharacterIdentity_GetThirdTrainer(MALE)), OBJ_EVENT_GFX_LEAF);
    EXPECT_EQ(CharacterIdentity_GetNormalOverworldGfxId(CharacterIdentity_GetThirdTrainer(FEMALE)), OBJ_EVENT_GFX_RED);
    ExpectGraphicsInfo(OBJ_EVENT_GFX_LEAF);
    ExpectGraphicsInfo(OBJ_EVENT_GFX_RED);
}

TEST("Character identity: Red, Leaf and Blue palettes are available in Emerald")
{
    FreeAllSpritePalettes();
    EXPECT_NE(LoadObjectEventPalette(OBJ_EVENT_PAL_TAG_PLAYER_RED), 0xFF);
    EXPECT_NE(LoadObjectEventPalette(OBJ_EVENT_PAL_TAG_PLAYER_RED_REFLECTION), 0xFF);
    EXPECT_NE(LoadObjectEventPalette(OBJ_EVENT_PAL_TAG_PLAYER_GREEN), 0xFF);
    EXPECT_NE(LoadObjectEventPalette(OBJ_EVENT_PAL_TAG_PLAYER_GREEN_REFLECTION), 0xFF);
    EXPECT_NE(LoadObjectEventPalette(OBJ_EVENT_PAL_TAG_NPC_GREEN), 0xFF);
    EXPECT_NE(LoadPlayerObjectEventPalette(MALE), 0xFF);
    EXPECT_NE(LoadPlayerObjectEventPalette(FEMALE), 0xFF);
    FreeAllSpritePalettes();
}

TEST("Character identity: rescue partner uses isolated safe male back portrait")
{
    EXPECT_EQ(GetPartnerTrainerPic(TRAINER_PARTNER(PARTNER_RIVAL)), TRAINER_PIC_BRENDAN);
    EXPECT_NE((u32)GetTrainerBackPicCoords(TRAINER_PIC_BRENDAN), 0);
    EXPECT_NE((u32)GetTrainerBackPicPalette(TRAINER_PIC_BRENDAN), 0);
}
