#include "dolphin/types.h"

struct MessageFormat;

struct TextBuffer {
    virtual ~TextBuffer();
    virtual u8* Allocate(u32 size);
    virtual void Release(u8* data);

    u32 capacity;
    u8* data;
};

extern "C" {
u8* WriteFormattedMessage(MessageFormat*, u8*, const u8*);
void ReserveTextBuffer(TextBuffer*, u32);
u32 CountMessageBytes(const u8*);
void CopyMessageTokens(u8*, const u8*, u32);

u8* FormatMessageIntoBuffer(MessageFormat* format, u8* output, const u8* message) {
    WriteFormattedMessage(format, output, message);
    return output;
}

void SetTextBufferMessage(TextBuffer* buffer, const u8* message) {
    if (message) {
        ReserveTextBuffer(buffer, CountMessageBytes(message));
        CopyMessageTokens(buffer->data, message, 0);
    }
}
}
