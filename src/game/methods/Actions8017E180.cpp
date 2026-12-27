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

struct Billboard {
    enum Mode { Fixed, Screen, LockY, LockX, Rolled, Facing, PivotY, PivotX };

    Mode mode;
    Vec position, rotation, scale;
    f32 left, right, top, bottom;
    GXColor color;
    GXTexObj texture;
    f32 u0, u1, v0, v1;
};

extern "C" {
void __dl__FPv(void*);
void FindColorTrackKeys(ColorTrack*, ColorKey**, ColorKey**, f32);
void InterpolateColorKeys(ColorTrack*, GXColor*, const ColorKey*, const ColorKey*, f32);
void FindRotationTrackKeys(RotationTrack*, RotationKey**, RotationKey**, f32);
void InterpolateRotationKeys(RotationTrack*, Quaternion*, const RotationKey*, const RotationKey*, f32);

void SampleColorTrack(ColorTrack* track, GXColor* color) {
    ColorKey* left;
    ColorKey* right;
    FindColorTrackKeys(track, &left, &right, track->time);
    InterpolateColorKeys(track, color, left, right, track->time);
}

void SampleColorTrackAtProgress(ColorTrack* track, GXColor* color, f32 progress) {
    ColorKey* left;
    ColorKey* right;
    f32 time = track->TimeAtProgress(progress);
    FindColorTrackKeys(track, &left, &right, time);
    InterpolateColorKeys(track, color, left, right, time);
}

u32 StartColorTrack(ColorTrack* track, ColorTrack::Data* data) {
    return track->Start(data);
}

ColorTrack* SetColorTrackProgress(ColorTrack* track, f32 progress) {
    track->time = track->TimeAtProgress(progress);
    return track;
}

u32 StartScalarTrack(ScalarTrack* track, ScalarTrack::Data* data) {
    return track->Start(data);
}

ScalarTrack* SetScalarTrackProgress(ScalarTrack* track, f32 progress) {
    track->time = track->TimeAtProgress(progress);
    return track;
}

u32 StartRotationTrack(RotationTrack* track, RotationTrack::Data* data) {
    return track->Start(data);
}

RotationTrack* SetRotationTrackProgress(RotationTrack* track, f32 progress) {
    track->time = track->TimeAtProgress(progress);
    return track;
}

void SampleRotationTrack(RotationTrack* track, Quaternion* rotation) {
    RotationKey* left;
    RotationKey* right;
    FindRotationTrackKeys(track, &left, &right, track->time);
    InterpolateRotationKeys(track, rotation, left, right, track->time);
}

Billboard* DestroyBillboard(Billboard* billboard, s16 deleteFlag) {
    if (billboard && deleteFlag > 0) {
        __dl__FPv(billboard);
    }
    return billboard;
}

Billboard* SetBillboardBounds(Billboard* billboard, f32 left, f32 right, f32 top, f32 bottom) {
    billboard->left = left;
    billboard->right = right;
    billboard->top = top;
    billboard->bottom = bottom;
    return billboard;
}

Billboard* BuildBillboardXYCorners(Billboard* billboard, Vec* corners) {
    corners[0].x = billboard->left;
    corners[0].y = billboard->top;
    corners[0].z = 0.0f;
    corners[1].x = billboard->right;
    corners[1].y = billboard->top;
    corners[1].z = 0.0f;
    corners[2].x = billboard->right;
    corners[2].y = billboard->bottom;
    corners[2].z = 0.0f;
    corners[3].x = billboard->left;
    corners[3].y = billboard->bottom;
    corners[3].z = 0.0f;
    return billboard;
}

Billboard* BuildBillboardYZCorners(Billboard* billboard, Vec* corners) {
    corners[0].x = 0.0f;
    corners[0].y = billboard->left;
    corners[0].z = billboard->top;
    corners[1].x = 0.0f;
    corners[1].y = billboard->right;
    corners[1].z = billboard->top;
    corners[2].x = 0.0f;
    corners[2].y = billboard->right;
    corners[2].z = billboard->bottom;
    corners[3].x = 0.0f;
    corners[3].y = billboard->left;
    corners[3].z = billboard->bottom;
    return billboard;
}

Billboard* BuildBillboardXZCorners(Billboard* billboard, Vec* corners) {
    corners[0].x = billboard->top;
    corners[0].y = 0.0f;
    corners[0].z = billboard->left;
    corners[1].x = billboard->top;
    corners[1].y = 0.0f;
    corners[1].z = billboard->right;
    corners[2].x = billboard->bottom;
    corners[2].y = 0.0f;
    corners[2].z = billboard->right;
    corners[3].x = billboard->bottom;
    corners[3].y = 0.0f;
    corners[3].z = billboard->left;
    return billboard;
}
}
