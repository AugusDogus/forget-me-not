#include "dolphin/gx/GXStruct.h"
#include "dolphin/mtx.h"
#include "game/Frame.h"

struct IndexKey {
    s32 index;
    f32 time;
};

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

    void Tick();
    void FindKeys(Key** left, Key** right, f32 t);
};

template <class Key> void KeyTrack<Key>::Tick() {
    time = speed * (GetFrameTime() - start) / 1000.0f;
    if (time >= data->duration) {
        time -= data->duration;
        start = GetFrameTime();
    }
}

template <class Key> void KeyTrack<Key>::FindKeys(Key** left, Key** right, f32 t) {
    for (u32 i = 0; i < data->count; ++i) {
        if (t >= data->keys[i].time) {
            *left = &data->keys[i];
            *right = &data->keys[(i + 1) % data->count];
        }
    }
}

template struct KeyTrack<IndexKey>;
template struct KeyTrack<ColorKey>;
template struct KeyTrack<ScalarKey>;
template struct KeyTrack<RotationKey>;

extern "C" void InterpolateColorKeys(KeyTrack<ColorKey>*, GXColor* color, const ColorKey* left,
                            const ColorKey* right, f32 time) {
    f32 t = left->time == right->time ? 0.0f : (time - left->time) / (right->time - left->time);
    color->r = left->color.r + t * (right->color.r - left->color.r);
    color->g = left->color.g + t * (right->color.g - left->color.g);
    color->b = left->color.b + t * (right->color.b - left->color.b);
    color->a = left->color.a + t * (right->color.a - left->color.a);
}
