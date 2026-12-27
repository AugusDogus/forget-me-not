#pragma once

#include "game/ObjectPool.h"

struct FarmWorkPool;

struct FarmWorkSlot {
    FarmWorkPool* owner;
    u8* storage;
};

// The crop renderer and the farm task both access this storage. The original
// byte array at the end of the pool did not align a native RingBuffer.
struct FarmWorkPool {
    u32 id, modelSize, displaySize, groupModelSize, groupDisplaySize, count;
    FarmWorkSlot* slots;
    u8* storage;
    u32 stride;
    ObjectPool pool;
};
