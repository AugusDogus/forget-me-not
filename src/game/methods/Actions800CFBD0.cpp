#ifdef AWL_HOST
#include "game/LivestockRecord.h"
typedef CowController ReactionActor;
typedef Livestock LivestockData;
#else
#include "game/Field.h"

struct Livestock;
struct LivestockData;

struct LivestockAction {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};
typedef Livestock ReactionActor;
#endif

extern "C" {
void PlayLargeAnimalAction(ReactionActor*, const LivestockAction*);
void ApplyLivestockItemReaction(LivestockData*, LivestockAction*, s32 item);
void ApplyLivestockAnnoyancePenalty(LivestockData*, LivestockAction*);

void BeginCowItemReaction(ReactionActor* self) {
    LivestockAction action;
#ifdef AWL_HOST
    ApplyLivestockItemReaction(self->animal, &action, self->item);
#else
    ApplyLivestockItemReaction(Field<LivestockData*>(self, 0xD0), &action, Field<s32>(self, 0x120));
#endif
    PlayLargeAnimalAction(self, &action);
}

void BeginCowAnnoyanceReaction(ReactionActor* self) {
    LivestockAction action;
#ifdef AWL_HOST
    ApplyLivestockAnnoyancePenalty(self->animal, &action);
#else
    ApplyLivestockAnnoyancePenalty(Field<LivestockData*>(self, 0xD0), &action);
#endif
    PlayLargeAnimalAction(self, &action);
}
}
