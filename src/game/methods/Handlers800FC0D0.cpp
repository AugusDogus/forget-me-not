#include "game/Message.h"

struct FormatContext;

struct TextFormatter : Message {
    u8* output;
    FormatContext* context;
};

extern "C" {
u8* WriteFormattedMessage(FormatContext*, u8*, const u8*);
const u8* GetStringMessage(u16);
const u8* GetPhraseMessage(u16);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);

bool WriteStringMessageToken(TextFormatter* self, const u8* token) {
    self->output = WriteFormattedMessage(self->context, self->output,
                                         GetStringMessage(GetMessageTokenArgument(self, token, 0)));
    return false;
}

bool WritePhraseMessageToken(TextFormatter* self, const u8* token) {
    self->output = WriteFormattedMessage(self->context, self->output,
                                         GetPhraseMessage(GetMessageTokenArgument(self, token, 0)));
    return false;
}
}
