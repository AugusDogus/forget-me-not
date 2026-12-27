#include "game/Directions.h"
#include "game/MapWorld.h"

extern "C" {
double asin(double);
double atan2(double, double);
double sin(double);
double cos(double);

void GetItemScatterPosition(void*, Vec* out, const Vec* center, const Vec* direction, s32 index) {
    s32 count;
    s32 current;
    s32 ring;
    s32 i;
    f32 radius;
    f32 start;
    f32 step;
    f32 angle;
    Vec point = origin;
    current = 0;
    for (ring = 0; ring < 3; ++ring) {
        radius = 0.7f + 0.7f * ring;
        step = 2.0f * f32(asin(0.4f / radius));
        count = s32(2.792527f / step);
        start = -f32(atan2(direction->x, direction->z)) - (count - 1) * step / 2.0f;
        for (i = 0; i < count; ++i) {
            angle = start + step * i;
            f32 sine = f32(sin(angle));
            point.x = center->x + radius * sine;
            f32 cosine = f32(cos(angle));
            point.z = center->z + -radius * cosine;
            if (current == index) {
                goto found;
            }
            ++current;
        }
    }

found:
    point.y = gMapWorld->GroundHeight(&point);
    *out = point;
}
}
