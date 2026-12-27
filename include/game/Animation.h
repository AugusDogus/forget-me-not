#ifndef GAME_ANIMATION_H
#define GAME_ANIMATION_H

#include "dolphin/mtx.h"

// Records begin with a signed frame number. The flags and interpolation
// modes determine the length of the component and control streams.
struct AnimationKey {
    s16 time;
};

// The upper three bits omit zero X, Y and Z components. W is always stored.
inline u32 QuaternionSize(u8 flags) {
    u32 count = 1;
    u8 x = (flags & 0x20) == 0;
    count += x;
    u8 y = (flags & 0x40) == 0;
    count += y;
    u8 z = (flags & 0x80) == 0;
    count += z;
    return count;
}

struct AnimationSection {
    f32 duration;
    u8* data;
    u16 count;
    u16 node;
    u8 format;  // component type in the high nibble, fractional bits in the low
    // Bits 0..4 select translation, scale, Euler angles, quaternion and matrix.
    u8 animated;
    u8 modes;
    u8 constant;

    u32 Stride() const;
    u32 ValueBytes() const;
    bool Interval(f32 t, u32, AnimationKey** first, AnimationKey** second) const;
};

struct AnimationClip {
    u32 version;
    u16 count;
    u16 field06;
#ifdef __MWERKS__
    AnimationSection sections[1]; // CodeWarrior requires a length on the trailing array.
#else
    AnimationSection sections[];
#endif

    AnimationSection* Find(u16 node);
};

struct AnimationBank {
    u32 version;

    AnimationBank* Unpack();
    AnimationClip* Clip(u32 group, u16 index);
};

void LoadAnimation(AnimationBank** out, const char* path);
void CloseAnimation(AnimationBank** out);

// Poses have their own bit order: scale, Euler, quaternion, translation, matrix.
struct AnimationPose {
    u8 flags;
    u8 field01[3];
    struct Transform {
        Vec scale;
        Quaternion rotation;
        Vec translation;
    };
    union {
        Transform transform;
        Mtx matrix;
    };

    void SetScale(f32 x, f32 y, f32 z);
    void SetEuler(f32 x, f32 y, f32 z);
    void SetQuaternion(f32 x, f32 y, f32 z, f32 w);
    void SetTranslation(f32 x, f32 y, f32 z);
    void SetMatrix(const Mtx m);
    void BlendRotation(const AnimationPose* first, const AnimationPose* second, f32 t);
    void BlendScale(const AnimationPose* first, const AnimationPose* second, f32 t);
    void BlendTranslation(const AnimationPose* first, const AnimationPose* second, f32 t);
    void Blend(const AnimationPose* first, const AnimationPose* second, f32 t);
};

void PoseMatrix(const AnimationPose* pose, Mtx out);

// Each key stores values for all active channels first, then curve controls.
struct KeyStream {
    u32 vectorBytes;
    f32 scale;
    u8 type;
    f32 fraction;
    u8* first;
    u8* firstControl;
    u8* second;
    u8* secondControl;
};

struct AnimationSample {
    f32 time;
    f32 field04;
    AnimationSection* section;
    AnimationPose* pose;
    u8 loop;

    void Sample();
    void Matrix(Mtx matrix, const AnimationKey* second);
    void Scale(KeyStream* keys);
    void Rotation(KeyStream* keys);
    void Translation(KeyStream* keys);
    f32 Fraction(const AnimationKey* first, const AnimationKey* second) const;
};

u32 ComponentSize(u8 type);
u32 ReadValues(u8 type, f32 scale, const void* source, f32* out, u8 count);
u32 ReadQuaternion(u8 type, f32 scale, const void* source, Quaternion* out, u8 flags);

void MixLinear(const f32* a, const f32* b, f32* result, f32 t);
void MixBezier(const f32* a, const f32* b, const f32* out, const f32* in, f32* result, f32 t);
void MixHermite(const f32* a, const f32* b, const f32* weights,
                const f32* out, const f32* in, f32* result);
void HermiteWeights(f32* weights, f32 t);
f32 EaseTime(f32 t, f32 from, f32 to);
void MixRotation(const Quaternion* a, const Quaternion* b, Quaternion* result, f32 t);
void MixRotationCurve(const Quaternion* a, const Quaternion* out, const Quaternion* in,
                      const Quaternion* b, Quaternion* result, f32 t);

struct Playback {
    f32 position, rate;
    u32 loop;
    f32 duration;
    AnimationClip* clip;
    Playback* next;
    f32 weight;

    void Reset();
    void SetClip(AnimationClip* data, f32 time);
    bool HasClip() const;
    void SetFraction(f32 t);
    void Rewind();
    void SetRate(f32 speed);
    void SetLoop(u8 repeat);
    u32 Looping() const;
    void CopyTo(Playback* target) const;
    bool Advance();
    void BlendNode(u32 node, AnimationPose* target, f32 factor);
    bool Sample(u32 node, AnimationPose* target);
    bool SampleNode(u32 node, AnimationPose* target);
    void Link(Playback* blend, f32 factor);
    void Unlink();
};

void CreatePlayback(Playback** out);
void DestroyPlayback(Playback** out);

#endif
