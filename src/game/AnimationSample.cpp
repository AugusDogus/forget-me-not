#include "game/Animation.h"
#include "game/Debug.h"

static f32 quaternionScale = 1.0f / 16384.0f;
static f32 easeScale = 1.0f / 16384.0f;
static u8 quaternionType = 3;
static u8 easeType = 3;
static char animationFile[] = "animPipe.cpp";
static char interpolationError[] = "Unknown interpolation setting!";

void SampleAnimation(AnimationSample* sample) {
    if (!sample) {
        return;
    }
    KeyStream keys;
    union {
        f32 vector[3];
        Quaternion rotation;
    } value;
    AnimationKey* a;
    AnimationKey* b;
    u32 offset;
    AnimationSection* section = sample->section;
    if (section->animated & 16) {
        section->Interval(sample->time, 0, &a, &b);
        sample->Matrix(reinterpret_cast<MtxPtr>(a), b);
        return;
    }
    keys.scale = 1.0f / (1 << (section->format & 15));
    keys.type = section->format >> 4;
    u8 constant = section->constant;
    u8* data = section->data;
    u8 animated = section->animated;
    if ((constant & 2) && !(animated & 2)) {
        data += ReadValues(keys.type, keys.scale, data, value.vector, 3);
        sample->pose->SetScale(value.vector[0], value.vector[1], value.vector[2]);
    }
    if ((constant & 8) && !(animated & 8)) {
        data += ReadQuaternion(quaternionType, quaternionScale, data, &value.rotation, animated);
        sample->pose->SetQuaternion(value.rotation.x, value.rotation.y,
                                    value.rotation.z, value.rotation.w);
    }
    if ((constant & 1) && !(animated & 1)) {
        ReadValues(keys.type, keys.scale, data, value.vector, 3);
        sample->pose->SetTranslation(value.vector[0], value.vector[1], value.vector[2]);
    }
    if ((animated & 31) && sample->section->Interval(sample->time, 0, &a, &b)) {
        keys.vectorBytes = 3 * ComponentSize(keys.type);
        keys.fraction = sample->Fraction(a, b);
        offset = 2 + sample->section->ValueBytes();
        u8* first = reinterpret_cast<u8*>(a);
        u8* second = reinterpret_cast<u8*>(b);
        keys.first = first + 2;
        keys.firstControl = first + offset;
        keys.second = second + 2;
        keys.secondControl = second + offset;
        if (animated & 2) {
            sample->Scale(&keys);
        }
        if (animated & 8) {
            sample->Rotation(&keys);
        }
        if (animated & 1) {
            sample->Translation(&keys);
        }
    }
}

void AnimationSample::Sample() {
    SampleAnimation(this);
}

void AnimationSample::Matrix(Mtx matrix, const AnimationKey*) {
    f32 scale = 1.0f / (1 << (section->format & 15));
    f32* data = &matrix[0][0];
    for (int i = 0; i < 12; ++i) {
        data[i] *= scale;
    }
    pose->SetMatrix(matrix);
}

void AnimationSample::Scale(KeyStream* keys) {
    f32 first[3], second[3], result[3], out[3], in[3], weights[4], from, to;
    keys->first += ReadValues(keys->type, keys->scale, keys->first, first, 3);
    keys->second += ReadValues(keys->type, keys->scale, keys->second, second, 3);
    f32 t = keys->fraction;
    switch ((section->modes >> 2) & 3) {
    case 0:
        result[0] = first[0];
        result[1] = first[1];
        result[2] = first[2];
        break;
    case 1:
        MixLinear(first, second, result, t);
        break;
    case 2:
        ReadValues(keys->type, keys->scale, keys->firstControl + keys->vectorBytes, out, 3);
        ReadValues(keys->type, keys->scale, keys->secondControl, in, 3);
        keys->firstControl += 2 * keys->vectorBytes;
        keys->secondControl += 2 * keys->vectorBytes;
        MixBezier(first, second, out, in, result, t);
        break;
    case 3: {
        u8* start = keys->firstControl + keys->vectorBytes;
        ReadValues(keys->type, keys->scale, start, out, 3);
        u8* ease = reinterpret_cast<u8*>(reinterpret_cast<unsigned long>(start) + keys->vectorBytes + 2);
        ReadValues(easeType, easeScale, ease, &from, 1);
        ReadValues(keys->type, keys->scale, keys->secondControl, in, 3);
        ReadValues(easeType, easeScale, keys->secondControl + 2 * keys->vectorBytes, &to, 1);
        keys->firstControl += 2 * keys->vectorBytes + 4;
        keys->secondControl += 2 * keys->vectorBytes + 4;
        t = EaseTime(t, from, to);
        HermiteWeights(weights, t);
        MixHermite(first, second, weights, out, in, result);
        break;
    }
    default:
        GameDebugReport(animationFile, 432, interpolationError);
        break;
    }
    pose->SetScale(result[0], result[1], result[2]);
}

void AnimationSample::Rotation(KeyStream* keys) {
    Quaternion result, first, second, out, in;
    f32 to, from;
    u8 flags = section->animated;
    u32 bytes = QuaternionSize(flags) * 2;
    keys->first += ReadQuaternion(quaternionType, quaternionScale, keys->first, &first, flags);
    keys->second += ReadQuaternion(quaternionType, quaternionScale, keys->second, &second, flags);
    f32 t = keys->fraction;
    switch ((section->modes >> 4) & 7) {
    case 4:
        ReadQuaternion(quaternionType, quaternionScale, keys->firstControl + bytes, &out, flags);
        ReadQuaternion(quaternionType, quaternionScale, keys->secondControl, &in, flags);
        keys->firstControl += 2 * bytes;
        keys->secondControl += 2 * bytes;
        MixRotationCurve(&first, &out, &in, &second, &result, t);
        break;
    case 5:
        ReadQuaternion(quaternionType, quaternionScale, keys->firstControl + bytes, &out, flags);
        ReadQuaternion(quaternionType, quaternionScale, keys->secondControl, &in, flags);
        keys->firstControl += 2 * bytes;
        keys->secondControl += 2 * bytes;
        ReadValues(easeType, easeScale, keys->secondControl, &to, 1);
        ReadValues(easeType, easeScale, keys->firstControl + 2, &from, 1);
        keys->firstControl += 4;
        keys->secondControl += 4;
        t = EaseTime(t, from, to);
        MixRotationCurve(&first, &out, &in, &second, &result, t);
        break;
    case 7:
        ReadQuaternion(quaternionType, quaternionScale, keys->firstControl, &out, flags);
        ReadQuaternion(quaternionType, quaternionScale, keys->secondControl, &in, flags);
        keys->firstControl += bytes;
        keys->secondControl += bytes;
        MixRotationCurve(&first, &out, &in, &second, &result, t);
        break;
    case 6:
        MixRotation(&first, &second, &result, t);
        break;
    case 0:
        result.x = first.x;
        result.y = first.y;
        result.z = first.z;
        result.w = first.w;
        break;
    default:
        GameDebugReport(animationFile, 527, interpolationError);
        break;
    }
    pose->SetQuaternion(result.x, result.y, result.z, result.w);
}

void AnimationSample::Translation(KeyStream* keys) {
    f32 first[3], second[3], result[3], out[3], in[3], weights[4], from, to;
    keys->first += ReadValues(keys->type, keys->scale, keys->first, first, 3);
    keys->second += ReadValues(keys->type, keys->scale, keys->second, second, 3);
    f32 t = keys->fraction;
#ifdef __MWERKS__
    // Retail leaves the offset for Bezier and Hermite translation (modes 2 and 3)
    // uninitialized. At the call in SampleAnimation, r29 still holds the data
    // cursor after the constant channels. All disc tracks use modes 0 or 1.
    u32 offset;
#else
    // Scale and Rotation have already advanced both control cursors.
    const u32 offset = 0;
#endif

    switch (section->modes & 3) {
    case 0:
        result[0] = first[0];
        result[1] = first[1];
        result[2] = first[2];
        break;
    case 1:
        MixLinear(first, second, result, t);
        break;
    case 2:
        ReadValues(keys->type, keys->scale, keys->firstControl + offset + keys->vectorBytes, out, 3);
        ReadValues(keys->type, keys->scale, keys->secondControl + offset, in, 3);
        MixBezier(first, second, out, in, result, t);
        break;
    case 3: {
        const u8* incoming;
        const u8* outgoing = keys->firstControl + offset + keys->vectorBytes;
        ReadValues(keys->type, keys->scale, outgoing, out, 3);
        const u8* ease = outgoing + keys->vectorBytes + 2;
        ReadValues(easeType, easeScale, ease, &from, 1);
        incoming = keys->secondControl + offset;
        ReadValues(keys->type, keys->scale, incoming, in, 3);
        ReadValues(easeType, easeScale, incoming + 2 * keys->vectorBytes, &to, 1);
        t = EaseTime(t, from, to);
        HermiteWeights(weights, t);
        MixHermite(first, second, weights, out, in, result);
        break;
    }
    default:
        GameDebugReport(animationFile, 684, interpolationError);
        break;
    }
    pose->SetTranslation(result[0], result[1], result[2]);
}
