#include "game/MapResources.h"
#include "game/MapWorld.h"
#include "game/VectorMath.h"

extern "C" double cos(double);

// The caller supplies a separate heading copy, which is normalized in place.
extern "C" s32 ProbeMapJumpSurface(MapWorld*, const Vec* position, Vec* __restrict direction, f32 distance,
                           f32 angle) {
    CollisionRecord record;
    Vec triangle[3];
    Vec from, to, offset;
    Vec normal, edge2, edge1;
    u32 flags;

    if (!gMapResources->Loaded(5)) {
        return 7;
    }
    if (direction->x == 0.0f && direction->z == 0.0f) {
        return 7;
    }
    CopyVector(&from, position);
    direction->y = 0.0f;
    PSVECNormalize(direction, direction);
    PSVECScale(direction, &offset, distance);
    PSVECAdd(&from, &offset, &to);

    gMapResources->Data(5)->Select(&record, position);
    if (!record.Intersect(&from, &to, triangle, &flags)) {
        return 7;
    }
    flags &= 0xFFF;
    PSVECSubtract(&triangle[1], &triangle[0], &edge1);
    PSVECSubtract(&triangle[2], &triangle[0], &edge2);
    PSVECCrossProduct(&edge1, &edge2, &normal);
    PSVECNormalize(&normal, &normal);
    f32 dot = PSVECDotProduct(direction, &normal);
    if (dot < 0.0f) {
        dot = -dot;
    }
    if (dot < static_cast<f32>(cos(angle))) {
        return 7;
    }
    return flags;
}
