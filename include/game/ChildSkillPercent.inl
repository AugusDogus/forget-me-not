#ifndef GAME_CHILD_SKILL_PERCENT_INL
#define GAME_CHILD_SKILL_PERCENT_INL

#include "game/SaveGame.h"

static inline u32 AbilityPercent(s32 index) {
    u32 amount = GetChildSkillAbility(&gSaveGame->childStats, index);
    return amount * 100 / GetChildAbilityLimit(&gSaveGame->childStats, index);
}

static inline u32 InterestPercent(s32 index) {
    u32 amount = GetChildSkillInterest(&gSaveGame->childStats, index);
    return amount * 100 / GetChildSkillInterestLimit(&gSaveGame->childStats, index);
}

#endif
