#include "global.h"
#include "test/battle.h"

SINGLE_BATTLE_TEST("Ancestral Resonance cannot be triggered before an unlock condition is met")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        NONE_OF {
            ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, player);
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_INFERNAPE);
    }
}

SINGLE_BATTLE_TEST("Ancestral Resonance unlocks after knocking out an opponent and persists across switches")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_CATERPIE) { HP(1); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_EMBER); SEND_OUT(opponent, 1); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        MESSAGE("Infernape's Ancestral Relic is resonating with ancestral power!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, player);
        MESSAGE("Infernape achieved Ancestral Resonance!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_INFERNAPE_ANCESTRAL);
        EXPECT_EQ(player->ability, ABILITY_CLOUD_SOVEREIGN);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_INFERNAPE);
    }
}

SINGLE_BATTLE_TEST("Ancestral Resonance unlocks when HP drops to or below 50 percent even if healed")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); HP(200); MaxHP(200); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_BELLY_DRUM); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_REST); MOVE(opponent, MOVE_CELEBRATE); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_INFERNAPE_ANCESTRAL);
    }
}

SINGLE_BATTLE_TEST("Ancestral Resonance unlocks in Singles when a party ally faints")
{
    GIVEN {
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(1); }
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); Speed(10); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); }
    } WHEN {
        TURN { MOVE(opponent, MOVE_TACKLE); SEND_OUT(player, 1); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, player);
    } THEN {
        EXPECT_EQ(player->species, SPECIES_INFERNAPE_ANCESTRAL);
    }
}

DOUBLE_BATTLE_TEST("Ancestral Resonance unlocks in Doubles when a partner faints")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); Speed(10); }
        PLAYER(SPECIES_WOBBUFFET) { HP(1); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(5); }
    } WHEN {
        TURN { MOVE(opponentLeft, MOVE_TACKLE, target: playerRight); }
        TURN { MOVE(playerLeft, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, playerLeft);
    } THEN {
        EXPECT_EQ(playerLeft->species, SPECIES_INFERNAPE_ANCESTRAL);
    }
}

SINGLE_BATTLE_TEST("Cloud Sovereign boosts STAB from 1.5x to 2.0x", s16 damage)
{
    bool32 transform;
    PARAMETRIZE { transform = FALSE; }
    PARAMETRIZE { transform = TRUE; }
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); HP(100); MaxHP(200); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        if (transform)
            TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
        TURN { MOVE(player, MOVE_EMBER); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EMBER, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        // Base SpAtk goes 104 -> 124 AND STAB goes 1.5x -> 2.0x, so damage is strictly > 1.33x
        EXPECT_GT(results[1].damage, (results[0].damage * 4) / 3);
    }
}

SINGLE_BATTLE_TEST("Cloud Sovereign grants Adaptability 2.0x STAB directly", s16 damage)
{
    enum Ability ability;
    PARAMETRIZE { ability = ABILITY_BLAZE; }
    PARAMETRIZE { ability = ABILITY_CLOUD_SOVEREIGN; }
    GIVEN {
        PLAYER(SPECIES_CRAWDAUNT) { Ability(ability); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(player, MOVE_WATER_GUN); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_WATER_GUN, player);
        HP_BAR(opponent, captureDamage: &results[i].damage);
    } FINALLY {
        EXPECT_MUL_EQ(results[0].damage, Q_4_12(1.33), results[1].damage);
    }
}

SINGLE_BATTLE_TEST("Cloud Sovereign grants Ground immunity, Spikes immunity, and Arena Trap immunity")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); HP(100); MaxHP(200); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_DIGLETT) { Ability(ABILITY_ARENA_TRAP); Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); MOVE(opponent, MOVE_SPIKES); }
        TURN { MOVE(opponent, MOVE_EARTHQUAKE); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
    } SCENE {
        ABILITY_POPUP(player, ABILITY_CLOUD_SOVEREIGN);
        MESSAGE("It doesn't affect Infernape…");
        SWITCH_OUT_MESSAGE("Infernape");
        SEND_IN_MESSAGE("Wobbuffet");
        HP_BAR(player); // Wobbuffet takes Spikes
        SWITCH_OUT_MESSAGE("Wobbuffet");
        SEND_IN_MESSAGE("Infernape");
        NONE_OF {
            HP_BAR(player); // Infernape-Ancestral avoids Spikes
        }
    } THEN {
        EXPECT_EQ(player->species, SPECIES_INFERNAPE_ANCESTRAL);
    }
}

SINGLE_BATTLE_TEST("Cloud Sovereign Ground immunity is suppressed by Mold Breaker")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); HP(100); MaxHP(200); Speed(100); }
        OPPONENT(SPECIES_PINSIR) { Ability(ABILITY_MOLD_BREAKER); Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); MOVE(opponent, MOVE_EARTHQUAKE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EARTHQUAKE, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Cloud Sovereign Ground immunity is suppressed by Gravity")
{
    GIVEN {
        PLAYER(SPECIES_INFERNAPE) { Item(ITEM_ANCESTRAL_RELIC); HP(100); MaxHP(200); Speed(100); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); MOVE(opponent, MOVE_GRAVITY); }
        TURN { MOVE(opponent, MOVE_EARTHQUAKE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EARTHQUAKE, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Cloud Sovereign Ground immunity is suppressed by Iron Ball")
{
    GIVEN {
        PLAYER(SPECIES_CRAWDAUNT) { Ability(ABILITY_CLOUD_SOVEREIGN); Item(ITEM_IRON_BALL); }
        OPPONENT(SPECIES_WOBBUFFET);
    } WHEN {
        TURN { MOVE(opponent, MOVE_EARTHQUAKE); }
    } SCENE {
        ANIMATION(ANIM_TYPE_MOVE, MOVE_EARTHQUAKE, opponent);
        HP_BAR(player);
    }
}

SINGLE_BATTLE_TEST("Empoleon Ancestral Resonance unlocks after knocking out an opponent")
{
    GIVEN {
        PLAYER(SPECIES_EMPOLEON) { Item(ITEM_ANCESTRAL_RELIC); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_CATERPIE) { HP(1); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_SURF); SEND_OUT(opponent, 1); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        MESSAGE("Empoleon's Ancestral Relic is resonating with ancestral power!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, player);
        MESSAGE("Empoleon achieved Ancestral Resonance!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_EMPOLEON_ANCESTRAL);
        EXPECT_EQ(player->ability, ABILITY_CLOUD_SOVEREIGN);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_EMPOLEON);
    }
}

SINGLE_BATTLE_TEST("Torterra Ancestral Resonance unlocks after knocking out an opponent")
{
    GIVEN {
        PLAYER(SPECIES_TORTERRA) { Item(ITEM_ANCESTRAL_RELIC); Speed(100); }
        PLAYER(SPECIES_WOBBUFFET) { Speed(1); }
        OPPONENT(SPECIES_CATERPIE) { HP(1); Speed(1); }
        OPPONENT(SPECIES_WOBBUFFET) { Speed(1); }
    } WHEN {
        TURN { MOVE(player, MOVE_EARTHQUAKE); SEND_OUT(opponent, 1); }
        TURN { SWITCH(player, 1); }
        TURN { SWITCH(player, 0); }
        TURN { MOVE(player, MOVE_CELEBRATE, gimmick: GIMMICK_ANCESTRAL); }
    } SCENE {
        MESSAGE("Torterra's Ancestral Relic is resonating with ancestral power!");
        ANIMATION(ANIM_TYPE_GENERAL, B_ANIM_ANCESTRAL_RESONANCE, player);
        MESSAGE("Torterra achieved Ancestral Resonance!");
    } THEN {
        EXPECT_EQ(player->species, SPECIES_TORTERRA_ANCESTRAL);
        EXPECT_EQ(player->ability, ABILITY_CLOUD_SOVEREIGN);
        EXPECT_EQ(GetMonData(&gParties[B_TRAINER_PLAYER][0], MON_DATA_SPECIES), SPECIES_TORTERRA);
    }
}
