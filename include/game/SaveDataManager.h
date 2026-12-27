#ifndef GAME_SAVEDATAMANAGER_H
#define GAME_SAVEDATAMANAGER_H

#include "game/MemoryCards.h"
#include "game/PackedArray.h"
#ifdef AWL_HOST
#include "game/GameTime.h"
#endif

struct SaveStream {
#ifdef AWL_HOST
    enum Mode { Write, Read, Measure, Rejected };
    void Reject() { mode = Rejected; }
#else
    enum Mode { Write, Read, Measure };
#endif

    virtual ~SaveStream() {}
    virtual void Transfer(void* data, u32 length) = 0;
    virtual void TransferInt(s32* value) = 0;
    virtual void TransferBits(PackedArray* bits) = 0;
    virtual void Peek(void* data, u32 length) = 0;

#ifdef AWL_HOST
    // Animal records use the integer transfer slot for a GameTime. Only its
    // tick count is persistent, and that is not the first word on the host.
    void TransferTime(GameTime* time) { Transfer(&time->ticks, sizeof(time->ticks)); }
    void TransferStat(s32& value) { Transfer(&value, sizeof(value)); }
    void TransferFlag(u8& value) { Transfer(&value, sizeof(value)); }
#endif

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
