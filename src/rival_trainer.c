#include "global.h"
#include "data.h"
#include "rival_trainer.h"
#include "starter_ownership.h"
#include "constants/battle_ai.h"
#include "constants/battle_partner.h"
#include "constants/opponents.h"
#include "constants/pokemon.h"
#include "constants/species.h"

#define BLUE_MON(monSpecies, monLevel, ivValue) \
    { \
        .species = (monSpecies), \
        .lvl = (monLevel), \
        .iv = TRAINER_PARTY_IVS(ivValue, ivValue, ivValue, ivValue, ivValue, ivValue), \
        .gender = TRAINER_MON_RANDOM_GENDER, \
        .ball = POKEBALL_COUNT, \
        .nature = NATURE_HARDY, \
        .dynamaxLevel = MAX_DYNAMAX_LEVEL, \
    }

#define BLUE_TRAINER(pic, ai, partyArray) \
    { \
        .trainerName = _("BRENDAN"), \
        .trainerClass = TRAINER_CLASS_RIVAL, \
        .trainerPic = (pic), \
        .gender = TRAINER_GENDER_MALE, \
        .encounterMusic = TRAINER_ENCOUNTER_MUSIC_MALE, \
        .battleType = TRAINER_BATTLE_TYPE_SINGLES, \
        .aiFlags = (ai), \
        .multiTeamSize = MULTI_TEAM_SIZE_FULL, \
        .partySize = ARRAY_COUNT(partyArray), \
        .party = (partyArray), \
    }

#define BLUE_PARTNER_TRAINER(partyArray) \
    { \
        .trainerName = _("RIVAL"), \
        .trainerClass = TRAINER_CLASS_RIVAL, \
        .trainerPic = TRAINER_PIC_BRENDAN, \
        .gender = TRAINER_GENDER_MALE, \
        .encounterMusic = TRAINER_ENCOUNTER_MUSIC_MALE, \
        .battleType = TRAINER_BATTLE_TYPE_SINGLES, \
        .aiFlags = AI_FLAG_BASIC_TRAINER, \
        .multiTeamSize = MULTI_TEAM_SIZE_FULL, \
        .partySize = ARRAY_COUNT(partyArray), \
        .party = (partyArray), \
    }

// Route 103
static const struct TrainerMon sRoute103Chimchar[] = {
    BLUE_MON(SPECIES_CHIMCHAR, 5, 0),
};
static const struct TrainerMon sRoute103Piplup[] = {
    BLUE_MON(SPECIES_PIPLUP, 5, 0),
};
static const struct TrainerMon sRoute103Turtwig[] = {
    BLUE_MON(SPECIES_TURTWIG, 5, 0),
};

// Rustboro City / Route 104
static const struct TrainerMon sRustboroChimchar[] = {
    BLUE_MON(SPECIES_LOTAD, 13, 3),
    BLUE_MON(SPECIES_CHIMCHAR, 15, 6),
};
static const struct TrainerMon sRustboroPiplup[] = {
    BLUE_MON(SPECIES_SLUGMA, 13, 3),
    BLUE_MON(SPECIES_PIPLUP, 15, 6),
};
static const struct TrainerMon sRustboroTurtwig[] = {
    BLUE_MON(SPECIES_WINGULL, 13, 3),
    BLUE_MON(SPECIES_TURTWIG, 15, 6),
};

// Route 110
static const struct TrainerMon sRoute110Chimchar[] = {
    BLUE_MON(SPECIES_WINGULL, 18, 6),
    BLUE_MON(SPECIES_LOMBRE, 18, 6),
    BLUE_MON(SPECIES_MONFERNO, 20, 12),
};
static const struct TrainerMon sRoute110Piplup[] = {
    BLUE_MON(SPECIES_LOMBRE, 18, 6),
    BLUE_MON(SPECIES_SLUGMA, 18, 6),
    BLUE_MON(SPECIES_PRINPLUP, 20, 12),
};
static const struct TrainerMon sRoute110Turtwig[] = {
    BLUE_MON(SPECIES_SLUGMA, 18, 6),
    BLUE_MON(SPECIES_WINGULL, 18, 6),
    BLUE_MON(SPECIES_GROTLE, 20, 12),
};

// Route 119
static const struct TrainerMon sRoute119Chimchar[] = {
    BLUE_MON(SPECIES_PELIPPER, 29, 12),
    BLUE_MON(SPECIES_LOMBRE, 29, 12),
    BLUE_MON(SPECIES_MONFERNO, 31, 18),
};
static const struct TrainerMon sRoute119Piplup[] = {
    BLUE_MON(SPECIES_LOMBRE, 29, 12),
    BLUE_MON(SPECIES_SLUGMA, 29, 12),
    BLUE_MON(SPECIES_PRINPLUP, 31, 18),
};
static const struct TrainerMon sRoute119Turtwig[] = {
    BLUE_MON(SPECIES_SLUGMA, 29, 12),
    BLUE_MON(SPECIES_PELIPPER, 29, 12),
    BLUE_MON(SPECIES_GROTLE, 31, 18),
};

// Lilycove City
static const struct TrainerMon sLilycoveChimchar[] = {
    BLUE_MON(SPECIES_TROPIUS, 31, 18),
    BLUE_MON(SPECIES_PELIPPER, 32, 18),
    BLUE_MON(SPECIES_LUDICOLO, 32, 18),
    BLUE_MON(SPECIES_MONFERNO, 34, 24),
};
static const struct TrainerMon sLilycovePiplup[] = {
    BLUE_MON(SPECIES_TROPIUS, 31, 18),
    BLUE_MON(SPECIES_LUDICOLO, 32, 18),
    BLUE_MON(SPECIES_SLUGMA, 32, 18),
    BLUE_MON(SPECIES_PRINPLUP, 34, 24),
};
static const struct TrainerMon sLilycoveTurtwig[] = {
    BLUE_MON(SPECIES_TROPIUS, 31, 18),
    BLUE_MON(SPECIES_SLUGMA, 32, 18),
    BLUE_MON(SPECIES_PELIPPER, 32, 18),
    BLUE_MON(SPECIES_GROTLE, 34, 24),
};

static const struct Trainer sRoute103Blue[3] = {
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG,
        AI_FLAG_CHECK_BAD_MOVE | AI_FLAG_TRY_TO_FAINT | AI_FLAG_FORCE_SETUP_FIRST_TURN,
        sRoute103Chimchar),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_BASIC_TRAINER, sRoute103Piplup),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_BASIC_TRAINER, sRoute103Turtwig),
};

static const struct Trainer sRustboroBlue[3] = {
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_CHECK_BAD_MOVE, sRustboroChimchar),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_CHECK_BAD_MOVE, sRustboroPiplup),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_CHECK_BAD_MOVE, sRustboroTurtwig),
};

static const struct Trainer sRoute110Blue[3] = {
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_BASIC_TRAINER, sRoute110Chimchar),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_BASIC_TRAINER, sRoute110Piplup),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_EARLY_FRLG, AI_FLAG_BASIC_TRAINER, sRoute110Turtwig),
};

static const struct Trainer sRoute119Blue[3] = {
    BLUE_TRAINER(TRAINER_PIC_RIVAL_LATE_FRLG, AI_FLAG_BASIC_TRAINER, sRoute119Chimchar),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_LATE_FRLG, AI_FLAG_BASIC_TRAINER, sRoute119Piplup),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_LATE_FRLG, AI_FLAG_BASIC_TRAINER, sRoute119Turtwig),
};

static const struct Trainer sLilycoveBlue[3] = {
    BLUE_TRAINER(TRAINER_PIC_RIVAL_LATE_FRLG, AI_FLAG_BASIC_TRAINER, sLilycoveChimchar),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_LATE_FRLG, AI_FLAG_BASIC_TRAINER, sLilycovePiplup),
    BLUE_TRAINER(TRAINER_PIC_RIVAL_LATE_FRLG, AI_FLAG_BASIC_TRAINER, sLilycoveTurtwig),
};

// Rescue partner: Taillow and Ralts are unchanged; the middle slot is Blue's
// Sinnoh counter-starter.
#define BLUE_PARTNER_STARTER(starterSpecies) \
    { \
        .species = (starterSpecies), \
        .gender = TRAINER_MON_RANDOM_GENDER, \
        .ev = TRAINER_PARTY_EVS(6, 0, 0, 252, 252, 0), \
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20), \
        .lvl = 16, \
        .ball = POKEBALL_COUNT, \
        .nature = NATURE_TIMID, \
        .dynamaxLevel = MAX_DYNAMAX_LEVEL, \
    }

static const struct TrainerMon sPartnerChimcharParty[] = {
    {
        .species = SPECIES_TAILLOW,
        .gender = TRAINER_MON_RANDOM_GENDER,
        .ev = TRAINER_PARTY_EVS(6, 252, 0, 252, 0, 0),
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20),
        .lvl = 16,
        .ball = POKEBALL_COUNT,
        .nature = NATURE_JOLLY,
        .dynamaxLevel = MAX_DYNAMAX_LEVEL,
        .moves = {
            MOVE_WING_ATTACK,
            MOVE_QUICK_ATTACK,
            MOVE_FOCUS_ENERGY,
            MOVE_GROWL,
        },
    },
    BLUE_PARTNER_STARTER(SPECIES_CHIMCHAR),
    {
        .species = SPECIES_RALTS,
        .gender = TRAINER_MON_RANDOM_GENDER,
        .ev = TRAINER_PARTY_EVS(6, 0, 0, 252, 252, 0),
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20),
        .lvl = 15,
        .ball = POKEBALL_COUNT,
        .nature = NATURE_MODEST,
        .dynamaxLevel = MAX_DYNAMAX_LEVEL,
        .moves = {
            MOVE_CONFUSION,
            MOVE_DOUBLE_TEAM,
            MOVE_GROWL,
            MOVE_TELEPORT,
        },
    },
};

static const struct TrainerMon sPartnerPiplupParty[] = {
    {
        .species = SPECIES_TAILLOW,
        .gender = TRAINER_MON_RANDOM_GENDER,
        .ev = TRAINER_PARTY_EVS(6, 252, 0, 252, 0, 0),
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20),
        .lvl = 16,
        .ball = POKEBALL_COUNT,
        .nature = NATURE_JOLLY,
        .dynamaxLevel = MAX_DYNAMAX_LEVEL,
        .moves = {
            MOVE_WING_ATTACK,
            MOVE_QUICK_ATTACK,
            MOVE_FOCUS_ENERGY,
            MOVE_GROWL,
        },
    },
    BLUE_PARTNER_STARTER(SPECIES_PIPLUP),
    {
        .species = SPECIES_RALTS,
        .gender = TRAINER_MON_RANDOM_GENDER,
        .ev = TRAINER_PARTY_EVS(6, 0, 0, 252, 252, 0),
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20),
        .lvl = 15,
        .ball = POKEBALL_COUNT,
        .nature = NATURE_MODEST,
        .dynamaxLevel = MAX_DYNAMAX_LEVEL,
        .moves = {
            MOVE_CONFUSION,
            MOVE_DOUBLE_TEAM,
            MOVE_GROWL,
            MOVE_TELEPORT,
        },
    },
};

static const struct TrainerMon sPartnerTurtwigParty[] = {
    {
        .species = SPECIES_TAILLOW,
        .gender = TRAINER_MON_RANDOM_GENDER,
        .ev = TRAINER_PARTY_EVS(6, 252, 0, 252, 0, 0),
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20),
        .lvl = 16,
        .ball = POKEBALL_COUNT,
        .nature = NATURE_JOLLY,
        .dynamaxLevel = MAX_DYNAMAX_LEVEL,
        .moves = {
            MOVE_WING_ATTACK,
            MOVE_QUICK_ATTACK,
            MOVE_FOCUS_ENERGY,
            MOVE_GROWL,
        },
    },
    BLUE_PARTNER_STARTER(SPECIES_TURTWIG),
    {
        .species = SPECIES_RALTS,
        .gender = TRAINER_MON_RANDOM_GENDER,
        .ev = TRAINER_PARTY_EVS(6, 0, 0, 252, 252, 0),
        .iv = TRAINER_PARTY_IVS(20, 20, 20, 20, 20, 20),
        .lvl = 15,
        .ball = POKEBALL_COUNT,
        .nature = NATURE_MODEST,
        .dynamaxLevel = MAX_DYNAMAX_LEVEL,
        .moves = {
            MOVE_CONFUSION,
            MOVE_DOUBLE_TEAM,
            MOVE_GROWL,
            MOVE_TELEPORT,
        },
    },
};

static const struct Trainer sPartnerBlue[3] = {
    BLUE_PARTNER_TRAINER(sPartnerChimcharParty),
    BLUE_PARTNER_TRAINER(sPartnerPiplupParty),
    BLUE_PARTNER_TRAINER(sPartnerTurtwigParty),
};

static s32 GetBlueStarterIndex(void)
{
    switch (StarterOwnership_GetOwnedLine())
    {
    case STARTER_LINE_TURTWIG:
        return 0; // Blue uses Chimchar.
    case STARTER_LINE_CHIMCHAR:
        return 1; // Blue uses Piplup.
    case STARTER_LINE_PIPLUP:
        return 2; // Blue uses Turtwig.
    default:
        return -1;
    }
}

const struct Trainer *RivalTrainer_GetOverlay(u16 trainerId)
{
    if (!StarterOwnership_IsNewSystem())
        return NULL;

    if (trainerId == TRAINER_PARTNER(PARTNER_RIVAL))
    {
        s32 starterIndex = GetBlueStarterIndex();
        if (starterIndex < 0)
            return NULL;
        return &sPartnerBlue[starterIndex];
    }

    switch (trainerId)
    {
    case TRAINER_BRENDAN_ROUTE_103_TREECKO:
        return &sRoute103Blue[0];
    case TRAINER_BRENDAN_ROUTE_103_TORCHIC:
        return &sRoute103Blue[1];
    case TRAINER_BRENDAN_ROUTE_103_MUDKIP:
        return &sRoute103Blue[2];
    case TRAINER_BRENDAN_RUSTBORO_TREECKO:
        return &sRustboroBlue[0];
    case TRAINER_BRENDAN_RUSTBORO_TORCHIC:
        return &sRustboroBlue[1];
    case TRAINER_BRENDAN_RUSTBORO_MUDKIP:
        return &sRustboroBlue[2];
    case TRAINER_BRENDAN_ROUTE_110_TREECKO:
        return &sRoute110Blue[0];
    case TRAINER_BRENDAN_ROUTE_110_TORCHIC:
        return &sRoute110Blue[1];
    case TRAINER_BRENDAN_ROUTE_110_MUDKIP:
        return &sRoute110Blue[2];
    case TRAINER_BRENDAN_ROUTE_119_TREECKO:
        return &sRoute119Blue[0];
    case TRAINER_BRENDAN_ROUTE_119_TORCHIC:
        return &sRoute119Blue[1];
    case TRAINER_BRENDAN_ROUTE_119_MUDKIP:
        return &sRoute119Blue[2];
    case TRAINER_BRENDAN_LILYCOVE_TREECKO:
        return &sLilycoveBlue[0];
    case TRAINER_BRENDAN_LILYCOVE_TORCHIC:
        return &sLilycoveBlue[1];
    case TRAINER_BRENDAN_LILYCOVE_MUDKIP:
        return &sLilycoveBlue[2];
    default:
        return NULL;
    }
}
