#ifndef GAME_RANDOM_H
#define GAME_RANDOM_H

#include "dolphin/types.h"

u32 NextRandom();
u32 ChooseWeighted(const u8* weights, u32 count);
#ifdef AWL_HOST
u32 AwlRandomState();
#endif

#endif
