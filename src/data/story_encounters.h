// Designated evil-organization encounters.
//
// trainerId   TRAINER_* constant from include/constants/opponents.h.
// rank        EVIL_RANK_* from include/story_systems.h.
// encounterId Unique id in 1..STORY_ENC_MAX-1, so two grunts on the same map never
//             share progress or rewards. EVIL_ENCOUNTER_ID_NONE (0) is not an
//             encounter; a zeroed save therefore means "no encounter active".

static const struct EvilEncounterDef sEvilEncounters[] =
{
    // First Team Aqua grunt, in Petalburg Woods. Reached before the first gym, which
    // makes it the practical end-to-end test for level scaling.
    { TRAINER_GRUNT_PETALBURG_WOODS, EVIL_RANK_GRUNT, EVIL_ENCOUNTER_PETALBURG_WOODS },
    // Second designated grunt. Used as the second opponent in the debug double battle
    // (Debug_EventScript_StoryDoubleEncounter), which exercises the two-opponent path.
    { TRAINER_GRUNT_RUSTURF_TUNNEL, EVIL_RANK_GRUNT, EVIL_ENCOUNTER_RUSTURF_TUNNEL },
};
