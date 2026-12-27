#include "game/Message.h"

struct MessageFormat;

struct MeasureMessage : Message {
    u32 size;
    MessageFormat* format;

    void AddMessageSize(u32 bytes) {
        // Embedded messages share the outer message's terminator.
        u32 contentBytes = bytes;
        if (bytes != 0) {
            contentBytes = bytes - 1;
        }
        size += contentBytes;
    }
};

extern "C" {
u32 GetMessageTokenArgument(const Message*, const u8*, s32);
u32 MeasureFormattedMessageBytes(MessageFormat*, const u8*);
const u8* GetStringMessage(u16);
const u8* GetPhraseMessage(u16);

bool MeasureStringMessageToken(MeasureMessage* self, const u8* token) {
    u32 bytes = MeasureFormattedMessageBytes(
        self->format, GetStringMessage(GetMessageTokenArgument(self, token, 0)));
    self->AddMessageSize(bytes);
    return false;
}

bool MeasurePhraseMessageToken(MeasureMessage* self, const u8* token) {
    u32 bytes = MeasureFormattedMessageBytes(
        self->format, GetPhraseMessage(GetMessageTokenArgument(self, token, 0)));
    self->AddMessageSize(bytes);
    return false;
}
}
