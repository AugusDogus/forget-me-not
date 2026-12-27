#include "game/Location.h"

bool InMap2(void*, s32 room, const Vec* point) {
    if (room != 1) {
        return false;
    }
    if (point->x < 178.0f || 207.0f < point->x) {
        return false;
    }
    if (point->z < 128.0f || 150.5f < point->z) {
        return false;
    }
    return true;
}
