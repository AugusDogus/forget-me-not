#ifndef TESTS_SAVE_STREAM_H
#define TESTS_SAVE_STREAM_H

#include <cassert>
#include <cstddef>
#include <cstring>

#include "game/SaveDataManager.h"

template <std::size_t N> struct SaveBuffer : SaveStream {
    u8 bytes[N];
    u32 cursor;
    u32 calls;

    SaveBuffer() : cursor(0), calls(0) { mode = Write; }

    void Transfer(void* address, u32 length) override {
        assert(length <= sizeof(bytes) - cursor);
        if (mode == Write) {
            std::memcpy(bytes + cursor, address, length);
        } else {
            assert(mode == Read);
            std::memcpy(address, bytes + cursor, length);
        }
        cursor += length;
        ++calls;
    }

    void Rewind() {
        mode = Read;
        cursor = calls = 0;
    }

    void TransferInt(s32* value) override { Transfer(value, sizeof(*value)); }
    void TransferBits(PackedArray*) override { assert(false); }
    void Peek(void*, u32) override { assert(false); }
};

template <std::size_t N> struct PackedSaveBuffer : SaveBuffer<N> {
    void TransferBits(PackedArray* bits) override {
        this->Transfer(bits->Data(), bits->Size());
    }
};

#endif
