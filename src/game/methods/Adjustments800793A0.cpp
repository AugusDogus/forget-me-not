#include "game/ChildStats.h"

extern "C" {
void SetChildAbilityPoints(ChildStats* stats, s32 index, u32 points) {
    if (points > 99999) {
        points = 99999;
    }
    stats->entries[index].abilityPoints = points;
}

void SetChildInterestPoints(ChildStats* stats, s32 index, u32 points) {
    if (points > 99999) {
        points = 99999;
    }
    stats->entries[index].interestPoints = points;
}
}
