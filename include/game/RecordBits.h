#ifndef GAME_RECORD_BITS_H
#define GAME_RECORD_BITS_H

#include "game/Task.h"

struct RecordBits : PackedBits {
    RecordBits(u32 size, u8* buffer) : PackedBits(size, buffer) {}

    virtual ~RecordBits() {}

    PriorityBit operator[](u32);
};

#endif
