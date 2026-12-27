#include "game/Field.h"

struct Livestock;
struct LivestockData;

struct LivestockAction {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};

extern "C" {
void PlayLargeAnimalAction(Livestock*, const LivestockAction*);
void ApplyLivestockItemReaction(LivestockData*, LivestockAction*, s32 item);
void ApplyLivestockAnnoyancePenalty(LivestockData*, LivestockAction*);

void BeginCowItemReaction(Livestock* animal) {
    LivestockAction action;
    ApplyLivestockItemReaction(Field<LivestockData*>(animal, 0xD0), &action, Field<s32>(animal, 0x120));
    PlayLargeAnimalAction(animal, &action);
}

void BeginCowAnnoyanceReaction(Livestock* animal) {
    LivestockAction action;
    ApplyLivestockAnnoyancePenalty(Field<LivestockData*>(animal, 0xD0), &action);
    PlayLargeAnimalAction(animal, &action);
}
}
