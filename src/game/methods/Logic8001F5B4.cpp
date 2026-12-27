#include "game/Barn.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"
#ifdef AWL_HOST
#include "game/SaveGame.h"
#endif

extern "C" {
#ifndef AWL_HOST
extern void* gSaveGame;
#endif
s32 GetAsciiKeyFlag(u8);
}

extern "C" u8 IsPlacementBlockedByBarnStall(MapWorld*, s32 room, const Vec* point) {
    u8 blocked = 0;
    Vec bounds[2] = {{-5.2f, 0.0f, -2.3f}, {-0.7f, 0.0f, -7.6f}};
    if (room != 7) {
        return 0;
    }
    for (u32 i = 0; i < 8; ++i) {
#ifdef AWL_HOST
        if (!gSaveGame->barn.Enabled(i)) {
#else
        if (!Field<Barn>(gSaveGame, 0x123D0).Enabled(i)) {
#endif
            continue;
        }
        f32 x = 8.1 * (i % 2);
        if (bounds[0].x + x > point->x || bounds[1].x + x < point->x) {
            continue;
        }
        // The original check uses the Y components of both vectors.
        f32 y = -3.8 * (i / 2);
        if (bounds[1].y + y > point->y || bounds[0].y + y < point->y) {
            continue;
        }
        blocked = 1;
    }
    return blocked;
}

extern "C" bool IsMapPathBlocked(MapWorld*, s32 room, const Vec* from, const Vec* to) {
    if (GetAsciiKeyFlag(0x6C)) {
        return false;
    }
    f32 dx = to->x - from->x;
    f32 dz = to->z - from->z;
    f32 length = SquareRoot(dx * dx + dz * dz);
    Vec previous, current, result;
    CopyVector(&current, from);
    f32 distance = 0.0f;
    do {
        CopyVector(&previous, &current);
        distance += 1.0f;
        if (distance >= length) {
            distance = length;
        }
        current.x = from->x + dx * (distance / length);
        current.z = from->z + dz * (distance / length);
        if (gMapWorld->Resolve(&result, room, &previous, &current, 0, 4, 0.0f, 0x943)) {
            return true;
        }
    } while (distance < length);
    return false;
}
