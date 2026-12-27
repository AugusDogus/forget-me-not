#include "game/Field.h"
#include "game/GameTime.h"
#include "game/PackedArray.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
#include "game/SaveGame.h"
#include "game/TextBuffer.h"

typedef MessageFormatter OrderMessage;
typedef TextBuffer MessageBuffer;
#else
extern "C" u8 lbl_802ADC6C[];

struct OrderMessage {
    void* vtable;
    const u8* strings[8];
    s32 numbers[8];
    s32 arguments[8];
    u32 flags;

    ~OrderMessage() {
        vtable = lbl_802ADC6C;
    }
};

struct MessageBuffer {
    void* vtable;
    u32 capacity;
    u8* data;
};
#endif

extern "C" {
const u8* GetMessageText(void*, u32, u32);
OrderMessage* ConstructMessageFormatter(OrderMessage*);
u32 MeasureFormattedMessageBytes(OrderMessage*, const u8*);
u8* FormatMessageIntoBuffer(OrderMessage*, u8*, const u8*);
u8* GetTextBufferData(const MessageBuffer*);
void ReserveTextBuffer(MessageBuffer*, u32);
MessageBuffer* ConstructTemporaryTextBufferFromMessage(MessageBuffer*, const u8*);
void DestroyTemporaryTextBuffer(MessageBuffer*, s16);
const u8* GetItemName(s32);
extern void* gMessageBank;
#ifdef AWL_HOST
bool FormatFarmOrderNotice(const AnimalOrders* self, MessageBuffer* output) {
    const AnimalOrders::Data& data = self->data;
    u32 flags = data.flags;
    if (!flags) return false;
    OrderMessage args;
    GameTime time;
    s32 slot = 5;
    if (flags & 0x40) args.arguments[slot--] = 8;
    if (flags & 0x9C) args.arguments[slot--] = 10;
    if (flags & 0xC) {
        args.arguments[slot--] = flags & 4 ? 3 : 4;
        time.ticks = data.secondDate;
        args.strings[0] = GetMessageText(gMessageBank, 0x41, time.Season());
        args.numbers[0] = time.Day() + 1;
        args.strings[1] = reinterpret_cast<const u8*>(data.kind == 0 ? data.secondName : data.firstName);
    }
    if (flags & 0x10) {
        args.arguments[slot--] = 5;
        u32 next = 2;
        for (s32 i = 0; i < 3; ++i) {
            if (data.ids[i]) args.strings[next++] = GetItemName(data.ids[i]);
        }
    }
    if (flags & 3) {
        args.arguments[slot--] = flags & 1 ? 1 : 2;
        time.ticks = data.date;
        args.strings[0] = GetMessageText(gMessageBank, 0x41, time.Season());
        args.numbers[0] = time.Day() + 1;
        args.strings[1] = reinterpret_cast<const u8*>(data.name);
    }
    if (flags & 0x20) args.arguments[slot--] = gSaveGame->eventFlags.completed.Test(0x135) ? 7 : 6;
    if (slot >= 0 && (flags & 0x80)) args.arguments[slot--] = 9;
    while (slot >= 0) args.arguments[slot--] = 11;
    args.numbers[2] = gSaveGame->field11A4C.amount.value;
    args.numbers[3] = gSaveGame->field11A30.amount.value;
    TemporaryTextBuffer source(GetMessageText(gMessageBank, 0x33, 0xBE));
#else
extern void* gSaveGame;

bool FormatFarmOrderNotice(const u8* self, MessageBuffer* output) {
    if (!Field<u32>(self, 0x60)) {
        return false;
    }
    void* messages = gMessageBank;
    void* save = gSaveGame;
    OrderMessage args;
    ConstructMessageFormatter(&args);
    GameTime time;
    s32 slot = 5;
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x40)) {
        args.arguments[slot] = 8;
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x9C)) {
        args.arguments[slot--] = 10;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0xC)) {
        if (Field<u32>(self, 0x60) & 4) {
            args.arguments[slot] = 3;
        } else {
            args.arguments[slot] = 4;
        }
        time.ticks = Field<u32>(self, 0x48);
        args.strings[0] = GetMessageText(messages, 0x41, time.Season());
        args.numbers[0] = time.Day() + 1;
        args.strings[1] = Field<u8>(self, 0x4E) == 0 ? self + 0x2F : self + 0x20;
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x10)) {
        args.arguments[slot] = 5;
        s32 i;
        u32 count = 0;
        for (i = 0; i < 3; ++i) {
            s32 id = Field<s32>(self + i * 4, 0x50);
            if (id != 0) {
                args.strings[static_cast<u32>(count++ + 2)] = GetItemName(id);
            }
        }
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 3)) {
        if (Field<u32>(self, 0x60) & 1) {
            args.arguments[slot] = 1;
        } else {
            args.arguments[slot] = 2;
        }
        time.ticks = Field<u32>(self, 0x1C);
        args.strings[0] = GetMessageText(messages, 0x41, time.Season());
        args.numbers[0] = time.Day() + 1;
        args.strings[1] = self + 8;
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x20)) {
        if (Field<PackedArray>(save, 0x120A4).Get(0x135)) {
            args.arguments[slot] = 7;
        } else {
            args.arguments[slot] = 6;
        }
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x80)) {
        args.arguments[slot--] = 9;
    }
    for (; slot >= 0; --slot) {
        args.arguments[slot] = 11;
    }
    args.numbers[2] = Field<s32>(save, 0x11A50);
    args.numbers[3] = Field<s32>(save, 0x11A34);
    MessageBuffer source;
    ConstructTemporaryTextBufferFromMessage(&source, GetMessageText(messages, 0x33, 0xBE));
#endif
    ReserveTextBuffer(output, MeasureFormattedMessageBytes(&args, GetTextBufferData(&source)));
    FormatMessageIntoBuffer(&args, GetTextBufferData(output), GetTextBufferData(&source));
#ifndef AWL_HOST
    DestroyTemporaryTextBuffer(&source, -1);
#endif
    return true;
}
}
