#ifndef GAME_CURVE_H
#define GAME_CURVE_H

#include "dolphin/types.h"

struct CurvePoint {
    f32 value, time;
};

f32 SampleCurve(const CurvePoint* points, u32 count, f32 time);

#endif
