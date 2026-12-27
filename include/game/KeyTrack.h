#ifndef GAME_KEY_TRACK_H
#define GAME_KEY_TRACK_H

#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"

struct ColorKey {
    GXColor color;
    f32 time;
};

struct ScalarKey {
    f32 value;
    f32 time;
    u8 reserved[0x1C];
};

struct RotationKey {
    Quaternion rotation;
    f32 time;
};

extern "C" u32 GetFrameClockMilliseconds();

template <class Key> struct KeyTrack {
    struct Data {
        u32 count;
        f32 duration;
        Key keys[1];
    };

    Data* data;
    u32 start;
    f32 time;
    f32 speed;

#ifdef AWL_HOST
    KeyTrack() : data(0), time(0.0f), speed(1.0f) {}
#endif
    void Tick();
    void FindKeys(Key** left, Key** right, f32 t);

    u32 Start(Data* source) {
        data = source;
        time = 0.0f;
        u32 now = GetFrameClockMilliseconds();
        start = now;
        speed = 1.0f;
        return now;
    }

    f32 TimeAtProgress(f32 progress) const {
        return data->duration * progress;
    }
};

typedef KeyTrack<ColorKey> ColorTrack;
typedef KeyTrack<ScalarKey> ScalarTrack;
typedef KeyTrack<RotationKey> RotationTrack;

#endif
