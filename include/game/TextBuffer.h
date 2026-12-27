#ifndef GAME_TEXT_BUFFER_H
#define GAME_TEXT_BUFFER_H

#include "dolphin/types.h"

struct TextBuffer {
    TextBuffer() : capacity(0), data(NULL) {}

#ifdef AWL_HOST
    virtual ~TextBuffer();
#else
    virtual ~TextBuffer() {
        Clear();
    }
#endif
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);

    void Clear() {
        if (data) {
            Release(data);
            capacity = 0;
            data = NULL;
        }
    }

    void Reserve(const u32& size) {
        u32 rounded = (size + 31) & ~31u;
        if (capacity < rounded) {
            Clear();
            capacity = rounded;
            data = Allocate(size);
        }
        *data = 0;
    }

    u32 capacity;
    u8* data;
};

struct TemporaryTextBuffer : TextBuffer {
    TemporaryTextBuffer();
    explicit TemporaryTextBuffer(u32 size);
    explicit TemporaryTextBuffer(const u8* message);
    virtual ~TemporaryTextBuffer();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);
};

#endif
