#include "dolphin/types.h"

extern "C" f32 GetBoardHalfWidthAtY(f32 y) {
    if (y < -152.0f || y > 184.0f) {
        return 0.0f;
    }
    if (y >= 16.0f) {
        return 192 - (s32)(6.0f + 4.0f * (y - 16.0f)) / 7;
    }
    return 192 - (s32)(6.0f + 4.0f * (16.0f - y)) / 7;
}

extern "C" f32 GetBoardHalfHeightAtX(f32 x) {
    if (x <= -192.0f || x >= 192.0f) {
        return 0.0f;
    }
    if (x >= -96.0f && x <= 96.0f) {
        return 168.0f;
    }
    f32 distance;
    if (x < 0.0f) {
        distance = (s32)(192.0f + x) * 7 / 4;
    } else {
        distance = (s32)(192.0f - x) * 7 / 4;
    }
    return distance;
}
