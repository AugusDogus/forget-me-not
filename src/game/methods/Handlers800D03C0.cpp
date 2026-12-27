#include "game/Field.h"

#ifdef AWL_HOST
#include "game/LivestockRecord.h"
typedef CowController Controller;
#else
struct Livestock;
struct LivestockGuide;
typedef Livestock Controller;
#endif

extern "C" {
u8 HasLivestockGuideTimedOut(LivestockGuide*);
void SetLargeAnimalState(Controller*, s32);

void CheckCowGuideTurnTimeout(Controller* self) {
#ifdef AWL_HOST
    if (HasLivestockGuideTimedOut(&self->guide)) {
#else
    if (HasLivestockGuideTimedOut(&Field<LivestockGuide>(self, 0x138))) {
#endif
        SetLargeAnimalState(self, 0);
    }
}
}
