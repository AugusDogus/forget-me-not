#ifndef GAME_OBJECT_POOL_H
#define GAME_OBJECT_POOL_H

#include "game/RingBuffer.h"

extern "C" {
void InitializeRingBuffer(RingBuffer*, u8**, u32, u32, u8*);
void ReleaseRingBufferStorage(RingBuffer*);
u8* AllocateRingBufferSlot(RingBuffer*);
bool FreeRingBufferSlot(RingBuffer*, u8*);
}

// On the host a virtual destructor would put a vptr over the first slot pointer.
struct ObjectPool : RingBuffer {
    ObjectPool() : RingBuffer() {}
    ~ObjectPool() { ReleaseRingBufferStorage(this); }
};

#endif
