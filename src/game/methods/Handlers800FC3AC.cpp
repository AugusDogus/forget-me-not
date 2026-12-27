#include "game/Message.h"

struct FormatContext;

struct TextFormatter : Message {
    u8* output;
    FormatContext* context;
};

extern "C" {
u8* WriteFormattedMessage(FormatContext*, u8*, const u8*);
u32 ResolveActorMessageIndex(const FormatContext*, u32);
const u8* GetPhraseMessage(u16);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);

s32 WriteActorPhraseToken(TextFormatter* self, const u8* token) {
    self->output = WriteFormattedMessage(self->context, self->output,
        GetPhraseMessage(ResolveActorMessageIndex(self->context, GetMessageTokenArgument(self, token, 0))));
    return 0;
}
}
