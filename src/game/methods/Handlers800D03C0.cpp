#include "game/Field.h"

struct Livestock;
struct LivestockGuide;

extern "C" {
u8 HasLivestockGuideTimedOut(LivestockGuide*);
void SetLargeAnimalState(Livestock*, s32);

void CheckCowGuideTurnTimeout(Livestock* self) {
    if (HasLivestockGuideTimedOut(&Field<LivestockGuide>(self, 0x138))) {
        SetLargeAnimalState(self, 0);
    }
}
}
