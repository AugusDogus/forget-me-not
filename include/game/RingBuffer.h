#ifndef GAME_RING_BUFFER_H
#define GAME_RING_BUFFER_H

#include "game/Memory.h"

struct RingBuffer {
    u8** slots;
    u32 capacity;
    u32 stride;
    u8* storage;
    bool ownsSlots;
    bool ownsStorage;
    u16 head;
    u16 tail;

#ifdef AWL_HOST
    void ResetSlots() {
        for (u32 i = 0; i < capacity; ++i) {
            slots[i] = storage + i * stride;
        }
        head = tail = 0;
    }
#endif

    bool Contains(const u8* p) const {
        if ((size_t)storage <= (size_t)p && ((size_t)p - (size_t)storage) % stride == 0 &&
            ((size_t)p - (size_t)storage) / stride < capacity) {
            return true;
        }
        return false;
    }
};

#endif
