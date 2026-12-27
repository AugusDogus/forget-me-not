#include "game/Field.h"
#include "game/GameTime.h"
#include "game/PackedArray.h"

extern "C" u8 lbl_802ADC6C[];

struct OrderMessage {
    void* vtable;
    const u8* text[8];
    s32 numbers[8];
    s32 options[8];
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
        args.options[slot] = 8;
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x9C)) {
        args.options[slot--] = 10;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0xC)) {
        if (Field<u32>(self, 0x60) & 4) {
            args.options[slot] = 3;
        } else {
            args.options[slot] = 4;
        }
        time.ticks = Field<u32>(self, 0x48);
        args.text[0] = GetMessageText(messages, 0x41, time.Season());
        args.numbers[0] = time.Day() + 1;
        args.text[1] = Field<u8>(self, 0x4E) == 0 ? self + 0x2F : self + 0x20;
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x10)) {
        args.options[slot] = 5;
        s32 i;
        u32 count = 0;
        for (i = 0; i < 3; ++i) {
            s32 id = Field<s32>(self + i * 4, 0x50);
            if (id != 0) {
                args.text[static_cast<u32>(count++ + 2)] = GetItemName(id);
            }
        }
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 3)) {
        if (Field<u32>(self, 0x60) & 1) {
            args.options[slot] = 1;
        } else {
            args.options[slot] = 2;
        }
        time.ticks = Field<u32>(self, 0x1C);
        args.text[0] = GetMessageText(messages, 0x41, time.Season());
        args.numbers[0] = time.Day() + 1;
        args.text[1] = self + 8;
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x20)) {
        if (Field<PackedArray>(save, 0x120A4).Get(0x135)) {
            args.options[slot] = 7;
        } else {
            args.options[slot] = 6;
        }
        --slot;
    }
    if (slot >= 0 && (Field<u32>(self, 0x60) & 0x80)) {
        args.options[slot--] = 9;
    }
    for (; slot >= 0; --slot) {
        args.options[slot] = 11;
    }
    args.numbers[2] = Field<s32>(save, 0x11A50);
    args.numbers[3] = Field<s32>(save, 0x11A34);
    MessageBuffer source;
    ConstructTemporaryTextBufferFromMessage(&source, GetMessageText(messages, 0x33, 0xBE));
    ReserveTextBuffer(output, MeasureFormattedMessageBytes(&args, GetTextBufferData(&source)));
    FormatMessageIntoBuffer(&args, GetTextBufferData(output), GetTextBufferData(&source));
    DestroyTemporaryTextBuffer(&source, -1);
    return true;
}
}
