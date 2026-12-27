#include "game/Curve.h"

static inline f32 Interpolate(f32 time, f32 y0, f32 x0, f32 y1, f32 x1) {
    f32 span = x1 - x0;
    f32 delta = y1 - y0;
    f32 t = time - x0;
    if (span == 0.0f) {
        return y0;
    }
    return y0 + delta * t / span;
}

f32 SampleCurve(const CurvePoint* points, u32 count, f32 time) {
    // The caller supplies at least one key, in increasing time order.
    for (u32 i = 1; i < count; ++i) {
        if (time <= points[i].time) {
            return Interpolate(time, points[i - 1].value, points[i - 1].time,
                               points[i].value, points[i].time);
        }
    }
    return points[count - 1].value;
}
