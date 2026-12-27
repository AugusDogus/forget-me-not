#include <cassert>
#include <cstring>
#include "game/PackedArray.h"
#include "game/Task.h"

static void writeReference(u8* buffer, u32 width, u32 index, u32 value) {
    for (u32 i = 0; i < width; ++i) {
        u32 bit = index * width + i;
        u8 mask = 1u << (bit % 8);
        u8& byte = buffer[bit / 8];
        if (value & (1u << i)) {
            byte |= mask;
        } else {
            byte &= ~mask;
        }
    }
}

static void checkWidth(u32 width) {
    u8 bytes[65];
    u8 expected[65];
    u8 copy[65] = {};
    PackedArray array(width, sizeof(bytes), bytes, 5);
    PackedArray other(width, sizeof(copy), copy, 0);
    assert(array.Data() == bytes && array.Size() == sizeof(bytes));
    assert(array.count == sizeof(bytes) * 8 / width);
    array.FillBytes(0xa5);
    std::memset(expected, 0xa5, sizeof(expected));
    u32 mask = (1ULL << width) - 1;
    for (u32 i = 0; i < array.count; ++i) {
        u32 value = (i * 0x3ce2acb9u) ^ 0xabcd1234u;
        u32 old = array.Get(i);
        {
            PackedValue element = array[i];
            assert(element.value == old);
            element.value = value;
            assert(array.Get(i) == old);
        }
        writeReference(expected, width, i, value);
        assert(array.Get(i) == (value & mask));
        assert(std::memcmp(bytes, expected, sizeof(bytes)) == 0);
    }
    other.Copy(array);
    for (u32 i = 0; i < array.count; ++i) {
        assert(array.Get(i) == other.Get(i));
    }
    array.Fill(0x1234);
    for (u32 i = 0; i < array.count; ++i) {
        assert(array.Get(i) == (0x1234 & mask));
    }
    array.Clear();
    for (u32 i = 0; i < array.count; ++i) {
        writeReference(expected, width, i, 5);
    }
    assert(std::memcmp(bytes, expected, sizeof(bytes)) == 0);
}

int main() {
    for (u32 width = 1; width <= 32; ++width) {
        checkWidth(width);
    }

    const u8 sample[] = {1, 2, 3, 4};
    u8 buffer[] = {0, 0, 0, 0xff};
    PackedArray array(2, 3, buffer, 0);
    array.Load(2, sample);
    assert(buffer[0] == 1 && buffer[1] == 2 && buffer[2] == 0);
    array.Load(sizeof(sample), sample);
    assert(buffer[2] == 3 && buffer[3] == 0xff);

    PriorityMask blocked;
    assert(blocked.count == 24 && blocked.Get(23) == 0);
    {
        PriorityBit bit = blocked[23];
        bit.value = 1;
    }
    assert(blocked.Get(23) == 1 && blocked.Data()[2] == 0x80);
    blocked.Clear();
    assert(blocked.Get(23) == 0);
}
