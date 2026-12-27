#include "game/ObjectTree.h"
#include "game/Field.h"
#include "game/Message.h"
#include "game/SaveGame.h"
#include "game/Virtual.h"
#include "dolphin/types.h"

extern "C" {
void DrawLampPointGlows(void*, const ObjectPoint*);

void DrawLampGlowNode(void* self, const ObjectNode* node) {
    for (u32 i = 0; i < node->count; ++i) {
        DrawLampPointGlows(self, node->Point(i));
    }
}

void DrawLampGlowBillboard(void*, const ObjectPoint*, const Vec*, s32);

Vec lampOffsets[] = {
    {0.0f, 4.1f, 0.0f},
    {0.0f, 4.0f, 0.0f},
    {-0.75f, 4.35f, 0.0f},
    {0.75f, 4.8f, 0.0f},
    {0.73f, 2.35f, 0.58f},
};

void DrawLampPointGlows(void* lamp, const ObjectPoint* point) {
    switch (point->id) {
    case 0:
        DrawLampGlowBillboard(lamp, point, &lampOffsets[0], 2);
        return;
    case 1:
        DrawLampGlowBillboard(lamp, point, &lampOffsets[1], 2);
        return;
    case 2:
        DrawLampGlowBillboard(lamp, point, &lampOffsets[2], 2);
        DrawLampGlowBillboard(lamp, point, &lampOffsets[3], 2);
        return;
    case 3:
        DrawLampGlowBillboard(lamp, point, &lampOffsets[4], 3);
        return;
    }
}

void DrawLampReflectionQuad(void*, const ObjectPoint*);

void DrawLampReflectionNode(void* self, const ObjectNode* node) {
    for (u32 i = 0; i < node->count; ++i) {
        DrawLampReflectionQuad(self, node->Point(i));
    }
}

s32 ResolveSavedNameIndex(s32 id) {
    SaveGame* save = gSaveGame;
    if (id >= 0x31 && id <= 0x40) {
        return id - 0xC;
    }
    if (id == save->dogId) {
        return 0x35;
    }
    if (id == save->catId) {
        return 0x36;
    }
    switch (id) {
    case 0:
        return 0;
    case 0x47:
        return 1;
    case 1:
        return 2;
    case 0x48:
        return 3;
    default:
        return 0x3B;
    }
}

s32 MeasureMessageNumberBytes(s32);

bool MeasureInlineNumberToken(Message* self, const u8* token) {
    u32 length = MeasureMessageNumberBytes(self->Argument(token, 0));
    if (length != 0) {
        --length;
    }
    Field<u32>(self, 0xC) = (length + ((length >> 1) & 1)) + (Field<u32>(self, 0xC) + 5);
    return false;
}
}

struct MessageWriter : Message {
    u8* output;
};

extern "C" bool WriteMessageTerminator(MessageWriter* self, const u8* token) {
    u32 length = self->Length(token);
    u8* out = self->output;
    for (u32 i = 0; i < length; ++i) {
        out[i] = token[i];
    }
    return false;
}

#ifdef AWL_HOST
#include "game/TextBuffer.h"
#else
struct TextBuffer {
    TextBuffer() : capacity(0), data(NULL) {}

    virtual ~TextBuffer();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);

    u32 capacity;
    u8* data;
};
#endif

extern "C" void ClearTextBuffer(TextBuffer*);

TextBuffer::~TextBuffer() {
    ClearTextBuffer(this);
}

extern "C" void ClearTextBuffer(TextBuffer* self) {
    if (self->data) {
        self->Release(self->data);
        self->capacity = 0;
        self->data = NULL;
    }
}

#ifdef AWL_HOST
extern "C" void ReserveTextBuffer(TextBuffer* self, u32 size) {
    self->Reserve(size);
}
#else
extern "C" void ReserveTextBuffer(void* self, u32 size) {
    u32 capacity = (size + 31) & ~31u;
    if (Field<u32>(self, 4) < capacity) {
        u8* data = Field<u8*>(self, 8);
        if (data) {
            static_cast<Method1<0, 0x10, void, u8*>*>(self)->Invoke(data);
            Field<u32>(self, 4) = 0;
            Field<u8*>(self, 8) = NULL;
        }
        Field<u32>(self, 4) = capacity;
        Field<u8*>(self, 8) = static_cast<Method1<0, 0xC, u8*, u32>*>(self)->Invoke(size);
    }
    *Field<u8*>(self, 8) = 0;
}

struct TemporaryTextBuffer : TextBuffer {
    TemporaryTextBuffer();
    virtual ~TemporaryTextBuffer();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
};
#endif

TemporaryTextBuffer::TemporaryTextBuffer() {}

extern "C" {
u32 CountMessageBytes(const u8*);
void CopyMessageTokens(u8*, const u8*, s32);

#ifdef AWL_HOST
void SetTextBufferMessage(TextBuffer*, const u8*);

TemporaryTextBuffer* AssignTemporaryTextMessage(TemporaryTextBuffer* self, const u8* message) {
    SetTextBufferMessage(self, message);
    return self;
}
#else
void* AssignTemporaryTextMessage(void* self, const u8* message) {
    if (message) {
        u32 size = CountMessageBytes(message);
        u32 capacity = (size + 31) & ~31u;
        if (Field<u32>(self, 4) < capacity) {
            u8* data = Field<u8*>(self, 8);
            if (data) {
                static_cast<Method1<0, 0x10, void, u8*>*>(self)->Invoke(data);
                Field<u32>(self, 4) = 0;
                Field<u8*>(self, 8) = NULL;
            }
            Field<u32>(self, 4) = capacity;
            Field<u8*>(self, 8) = static_cast<Method1<0, 0xC, u8*, u32>*>(self)->Invoke(size);
        }
        *Field<u8*>(self, 8) = 0;
        CopyMessageTokens(Field<u8*>(self, 8), message, 0);
    }
    return self;
}
#endif
}
