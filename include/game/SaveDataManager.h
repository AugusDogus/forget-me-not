#ifndef GAME_SAVEDATAMANAGER_H
#define GAME_SAVEDATAMANAGER_H

#include "game/MemoryCards.h"
#include "game/PackedArray.h"

struct SaveStream {
    enum Mode { Write, Read, Measure };

    virtual ~SaveStream() {}
    virtual void Transfer(void* data, u32 length) = 0;
    virtual void TransferInt(s32* value) = 0;
    virtual void TransferBits(PackedArray* bits) = 0;
    virtual void Peek(void* data, u32 length) = 0;

    Mode mode;
};

struct SaveDataManager : virtual SaveStream {
    SaveDataManager();
    virtual ~SaveDataManager();
    virtual void Transfer(void* data, u32 length);
    virtual void TransferInt(s32* value);
    virtual void TransferBits(PackedArray* bits);
    virtual void Peek(void* data, u32 length);

    MemoryCards::Status cardStatus;
    struct Header {
        u32 checksum;
        u32 usedSlots;
        u32 fields[2];
        u32 sequence;
        u8 slots[2];
        u16 flags;
    } header;
    u8* buffer;
    u8* cursor;
    s32 size;
    u32 checksum;
};

#endif
