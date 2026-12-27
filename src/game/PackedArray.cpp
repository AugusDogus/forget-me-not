#include "game/PackedArray.h"

// The retail constructors use 1, 2 or 10 bits per element. Each byte is
// consumed from the least significant bit first. The last byte can contain
// unused bits when the element width does not divide the buffer size.
static inline u32 ReadBits(u32 offset, u32 width, const u8* data) {
    u32 byte = offset / 8;
    u32 bit = offset % 8;
    u32 left = width;
    u32 take;
    u32 value = 0;
    while (left) {
        take = 8 - bit > left ? left : 8 - bit;
        u32 mask = ((1u << take) - 1) << bit;
        value |= ((data[byte] & mask) >> bit) << (width - left);
        left -= take;
        bit += take;
        if (bit >= 8) {
            bit = 0;
            ++byte;
        }
    }
    return value;
}

static inline void WriteBits(u32 offset, u32 width, u8* data, u32 value) {
    u32 byte = offset / 8;
    u32 bit = offset % 8;
    u32 left = width;
    u32 take;
    while (left) {
        take = 8 - bit > left ? left : 8 - bit;
        u32 mask = ((1u << take) - 1) << (width - left);
        u8 bits = data[byte];
#if defined(__MWERKS__)
        bits &= (u8)~(((1u << left) - 1) << bit);
#else
        // Avoid shifting a 32-bit integer by 32 on the host.
        bits &= (u8)~(((1ULL << left) - 1) << bit);
#endif
        bits |= (u8)(((value & mask) >> (width - left)) << bit);
        data[byte] = bits;
        left -= take;
        bit += take;
        if (bit >= 8) {
            bit = 0;
            ++byte;
        }
    }
}

inline PackedValue::PackedValue(u32 offset, u32 bits, u32 bytes, u8* buffer)
    : bitOffset(offset), width(bits), byteCount(bytes), data(buffer), value(0) {
    value = ReadBits(bitOffset, width, data);
}

PackedValue::PackedValue(const PackedValue& other)
    : bitOffset(other.bitOffset), width(other.width), byteCount(other.byteCount),
      data(other.data), value(other.value) {}

PackedValue::~PackedValue() {
    WriteBits(bitOffset, width, data, value);
}

PackedArray::PackedArray(u32 bits, u32 bytes, u8* buffer, u32 initial)
    : width(bits), byteCount(bytes), count(bytes * 8 / width), initialValue(initial), data(buffer) {}

PackedArray::~PackedArray() {}

u8* PackedArray::Data() {
    return data;
}

u32 PackedArray::Size() const {
    return byteCount;
}

void PackedArray::FillBytes(u8 byte) {
    u32 size = byteCount;
    u8* dest = Data();
    for (u32 i = 0; i < size; ++i) {
        dest[i] = byte;
    }
}

void PackedArray::Load(u32 size, const u8* src) {
    u8* dest = data;
    u32 bytes = byteCount;
    if (bytes > size) {
        bytes = size;
    }
    u8* out = dest;
    for (u32 i = 0; i < bytes; ++i) {
        *out++ = *src++;
    }
}

u32 PackedArray::Get(u32 index) const {
    return ReadBits(index * width, width, data);
}

PackedValue PackedArray::operator[](u32 index) {
    return PackedValue(index * width, width, byteCount, data);
}

void PackedArray::Fill(u32 value) {
    for (u32 i = 0; i < count; ++i) {
        WriteBits(i * width, width, data, value);
    }
}

void PackedArray::Clear() {
    Fill(initialValue);
}

void PackedArray::Copy(const PackedArray& other) {
    for (u32 i = 0; i < count; ++i) {
        WriteBits(i * width, width, data, other.Get(i));
    }
}
