#include "dolphin/types.h"
#include <stdarg.h>

struct TextBuffer {
    u8 data[8];
    char* start;
    char* cursor;
    u32 capacity;
};

extern "C" {
TextBuffer* activeBuffer;
u32 strlen(const char*);
int vsprintf(char*, const char*, va_list);
s32 AppendText(TextBuffer* buffer, const char* format, va_list args);

void PrintText(const char* format, ...) {
    if (activeBuffer) {
        va_list args;
        va_start(args, format);
        AppendText(activeBuffer, format, args);
        va_end(args);
    }
}

s32 AppendText(TextBuffer* buffer, const char* format, va_list args) {
    s32 length = 0;
    if (buffer->cursor + 2 * strlen(format) < buffer->start + buffer->capacity) {
        length = vsprintf(buffer->cursor, format, args);
        buffer->cursor += length + 1;
    }
    return length;
}
}
