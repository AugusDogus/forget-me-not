#include "game/Field.h"

struct ScalarKey;
template <class Key> struct KeyTrack;

extern "C" f32 InterpolateScalarKeys(KeyTrack<ScalarKey>*, const ScalarKey* left,
                                     const ScalarKey* right, f32 time) {
    f32 startTime, leftValue, endTime, t;

    startTime = Field<f32>(left, 4);
    endTime = Field<f32>(right, 4);
    if (startTime == endTime) {
        t = 0.0f;
    } else {
        t = (time - startTime) / (endTime - startTime);
    }
    leftValue = Field<f32>(left, 0);
    return leftValue + t * (Field<f32>(right, 0) - leftValue);
}
