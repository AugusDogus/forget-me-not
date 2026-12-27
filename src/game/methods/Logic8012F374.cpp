#include "dolphin/types.h"

extern "C" f32 InterpolateRangeValue(f32 start, f32 end, f32 from, f32 to, f32 position) {
    f32 span = to - from;
    f32 offset = position - from;
    f32 delta = end - start;
    if (0.0f == span) {
        return start;
    }
    return start + delta * offset / span;
}
