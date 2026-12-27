#include "game/Message.h"

struct MessageFormat;

struct MeasureMessage : Message {
    u32 size;
    MessageFormat* format;
};

extern "C" {
u32 MeasureFormattedMessageBytes(MessageFormat*, const u8*);
u32 ResolveActorMessageIndex(const MessageFormat*, u32);
const u8* GetPhraseMessage(u16);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);

bool MeasureActorPhraseToken(MeasureMessage* self, const u8* token) {
    u32 phraseId = ResolveActorMessageIndex(self->format, GetMessageTokenArgument(self, token, 0));
    u32 size = MeasureFormattedMessageBytes(self->format, GetPhraseMessage(phraseId));
    u32 length = size;
    if (size != 0) {
        length = size - 1;
    }
    self->size += length;
    return false;
}
}
