#ifndef GAME_COOKING_SKILL_H
#define GAME_COOKING_SKILL_H

#include "dolphin/types.h"

struct CookingSkill {
    void AddExperience(u32 amount);

    u8 field00[0x34];
    u16 points;
    u8 level;
};

struct DishHistory {
    DishHistory();
    bool Register(s32 item);

    u8 field00[8];
    s8 made[10];
};

#endif
