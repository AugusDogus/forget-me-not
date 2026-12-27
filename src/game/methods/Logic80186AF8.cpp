#include "game/Point2.h"
#include "game/VectorMath.h"

extern "C" f32 GetVectorLength2D(const Point2* vector) {
    return SquareRoot(vector->x * vector->x + vector->y * vector->y);
}

extern "C" s32 ClassifyDirectionSide2D(const Point2* start, const Point2* end, const Point2* direction) {
    f32 dx = end->x - start->x;
    f32 dy = end->y - start->y;
    f32 side = dx * direction->y - direction->x * dy;
    if (side > 0.0f) {
        return 1;
    }
    if (side < 0.0f) {
        return 0;
    }
    return 2;
}
