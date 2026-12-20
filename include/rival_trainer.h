#ifndef GUARD_RIVAL_TRAINER_H
#define GUARD_RIVAL_TRAINER_H

struct Trainer;

// Returns a new-system Sinnoh overlay for the existing male rival trainer IDs
// and the rival rescue partner. Returns NULL for legacy saves and all other IDs.
const struct Trainer *RivalTrainer_GetOverlay(u16 trainerId);

#endif // GUARD_RIVAL_TRAINER_H
