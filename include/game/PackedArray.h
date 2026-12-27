#ifndef GAME_PACKED_ARRAY_H
#define GAME_PACKED_ARRAY_H

#include "dolphin/types.h"

// The subscript operator returns a temporary. Its destructor writes the value
// back, including changes made through a derived, typed proxy.
struct PackedValue {
    PackedValue(u32 offset, u32 bits, u32 bytes, u8* buffer);
    PackedValue(const PackedValue& other);
    virtual ~PackedValue();

    u32 bitOffset;
    u32 width;
    u32 byteCount;
    u8* data;
    u32 value;
};

struct PackedArray {
    PackedArray(u32 bits, u32 bytes, u8* buffer, u32 initial);
    virtual ~PackedArray();

    u8* Data();
    u32 Size() const;
    void FillBytes(u8 byte);
    void Load(u32 size, const u8* src);
    u32 Get(u32 index) const;
    PackedValue operator[](u32 index);
    void Fill(u32 value);
    void Clear();
    void Copy(const PackedArray& other);

    u32 width;
    u32 byteCount;
    u32 count;
    u32 initialValue;
    u8* data;
};

#endif
