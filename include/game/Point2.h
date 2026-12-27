#ifndef GAME_POINT2_H
#define GAME_POINT2_H

#include "dolphin/types.h"

struct Point2 {
    f32 x, y;
};

extern "C" s32 ClassifyDirectionSide2D(const Point2* start, const Point2* end, const Point2* direction);

#endif
