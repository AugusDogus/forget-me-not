#ifndef GAME_MAP_CONDITION_H
#define GAME_MAP_CONDITION_H

#include "dolphin/types.h"

bool MapCondition(u32 id);

#ifdef AWL_HOST
extern "C" bool EvaluateMapObjectCondition(u32 condition);
extern "C" bool ShouldDrawMapObstacle(u32 id);
#endif

#endif
