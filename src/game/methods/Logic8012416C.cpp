#include "game/ChildSkillPercent.inl"
#include "game/Random.h"

static inline u32 RandomThreshold(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" s32 PickStrongChildAbility() {
    s32 choices[6];
    s32 count = 0;
    if (AbilityPercent(ChildStats::Ranching) >= 70) {
        choices[count++] = ChildStats::Ranching;
    }
    if (AbilityPercent(ChildStats::Farming) >= 70) {
        choices[count++] = ChildStats::Farming;
    }
    if (AbilityPercent(ChildStats::Athletics) >= 70) {
        choices[count++] = ChildStats::Athletics;
    }
    if (AbilityPercent(ChildStats::Music) >= 70) {
        choices[count++] = ChildStats::Music;
    }
    if (AbilityPercent(ChildStats::Art) >= 70) {
        choices[count++] = ChildStats::Art;
    }
    if (AbilityPercent(ChildStats::Scholarship) >= 70) {
        choices[count++] = ChildStats::Scholarship;
    }
    if (!count) {
        return -1;
    }
    return choices[RandomThreshold(1, count) - 1];
}

extern "C" s32 PickStrongChildInterest() {
    s32 choices[6];
    s32 count = 0;
    if (InterestPercent(ChildStats::Ranching) >= 75) {
        choices[count++] = ChildStats::Ranching;
    }
    if (InterestPercent(ChildStats::Farming) >= 75) {
        choices[count++] = ChildStats::Farming;
    }
    if (InterestPercent(ChildStats::Athletics) >= 75) {
        choices[count++] = ChildStats::Athletics;
    }
    if (InterestPercent(ChildStats::Music) >= 75) {
        choices[count++] = ChildStats::Music;
    }
    if (InterestPercent(ChildStats::Art) >= 75) {
        choices[count++] = ChildStats::Art;
    }
    if (InterestPercent(ChildStats::Scholarship) >= 75) {
        choices[count++] = ChildStats::Scholarship;
    }
    if (!count) {
        return -1;
    }
    return choices[RandomThreshold(1, count) - 1];
}
