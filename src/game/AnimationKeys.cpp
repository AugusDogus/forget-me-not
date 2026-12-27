#include "game/Animation.h"

static inline void AddVector(u32& bytes, u32 size, int mode) {
    bytes += 3 * size;
    switch (mode) {
    case 0:
    case 1:
        break;
    case 2:
        bytes += 6 * size;
        break;
    case 3:
        bytes += 6 * size + 4;
        break;
    }
}

bool AnimationSection::Interval(f32 t, u32, AnimationKey** first, AnimationKey** second) const {
    if (count < 2) {
        return false;
    }
    u8* start = data;
    u32 size = ComponentSize(format >> 4);
    u32 components = QuaternionSize(animated);
    if (constant & 1) {
        start += 3 * size;
    }
    if (constant & 2) {
        start += 3 * size;
    }
    if (constant & 8) {
        start += 2 * components;
    } else if (constant & 4) {
        start += 3 * size;
    }
    if (constant & 16) {
        start += 12 * size;
    }
    // At an exact key time use the interval ending at that key.
    u32 step = Stride();
    u32 i;
    AnimationKey* a = reinterpret_cast<AnimationKey*>(start);
    AnimationKey* b = reinterpret_cast<AnimationKey*>(start + step);
    u32 last = count - 2;
    for (i = 0; i < last; ++i) {
        if (t <= b->time) {
            break;
        }
        a = reinterpret_cast<AnimationKey*>(start + step * (i + 1));
        b = reinterpret_cast<AnimationKey*>(start + step * (i + 2));
    }
    *first = a;
    *second = b;
    return true;
}

u32 AnimationSection::Stride() const {
    u32 size = ComponentSize(format >> 4);
    u32 components = QuaternionSize(animated);
    u32 bytes = 2;
    if (animated & 1) {
        AddVector(bytes, size, modes & 3);
    }
    if (animated & 2) {
        AddVector(bytes, size, (modes >> 2) & 3);
    }
    if (animated & 8) {
        bytes += 2 * components;
        switch ((modes >> 4) & 7) {
        case 5:
            bytes += 2 * (size * components) + 4;
            break;
        case 4:
            bytes += 2 * (size * components);
            break;
        case 7:
            bytes += size * components;
            break;
        }
    } else if (animated & 4) {
        AddVector(bytes, size, (modes >> 4) & 7);
    }
    if (animated & 16) {
        bytes += 12 * size;
    }
    return bytes;
}

u32 AnimationSection::ValueBytes() const {
    u32 bytes = 0;
    u32 size = ComponentSize(format >> 4);
    u32 components = QuaternionSize(animated);
    if (animated & 1) {
        bytes += 3 * size;
    }
    if (animated & 2) {
        bytes += 3 * size;
    }
    if (animated & 8) {
        bytes += 2 * components;
    } else if (animated & 4) {
        bytes += 3 * size;
    }
    if (animated & 16) {
        bytes += 12 * size;
    }
    return bytes;
}

u32 ComponentSize(u8 type) {
    switch (type) {
    case 0:
    case 1:
        return 1;
    case 2:
    case 3:
        return 2;
    case 4:
        return 4;
    default:
        return 0;
    }
}

u32 ReadValues(u8 type, f32 scale, const void* source, f32* out, u8 count) {
    switch (type) {
    case 0:
        for (u8 i = 0; i < count; ++i) {
            out[i] = scale * static_cast<const u8*>(source)[i];
        }
        return count;
    case 1:
        for (u8 i = 0; i < count; ++i) {
            out[i] = scale * static_cast<const s8*>(source)[i];
        }
        return count;
    case 2:
        for (u8 i = 0; i < count; ++i) {
            out[i] = scale * static_cast<const u16*>(source)[i];
        }
        return count * 2;
    case 3:
        for (u8 i = 0; i < count; ++i) {
            out[i] = scale * static_cast<const s16*>(source)[i];
        }
        return count * 2;
    case 4:
        for (u8 i = 0; i < count; ++i) {
            out[i] = static_cast<const f32*>(source)[i];
        }
        return count * 4;
    default:
        return 0;
    }
}

u32 ReadQuaternion(u8 type, f32 scale, const void* source, Quaternion* out, u8 flags) {
    u32 count = 1;
    u8 x = (flags & 0x20) == 0;
    count += x;
    u8 y = (flags & 0x40) == 0;
    count += y;
    u8 z = (flags & 0x80) == 0;
    count += z;
    f32 data[4];
    ReadValues(type, scale, source, data, count);
    f32* input = data;
    out->x = x ? *input++ : 0.0f;
    out->y = y ? *input++ : 0.0f;
    out->z = z ? *input++ : 0.0f;
    out->w = *input;
    return count * 2;
}

f32 AnimationSample::Fraction(const AnimationKey* first, const AnimationKey* second) const {
    f32 delta = time - static_cast<f32>(first->time);
    f32 span = static_cast<f32>(second->time) - static_cast<f32>(first->time);
    if (span <= 0.0f) {
        return 0.0f;
    }
    if (delta <= 0.0f) {
        return 0.0f;
    }
    if (delta >= span) {
        return 1.0f;
    }
    return delta / span;
}
