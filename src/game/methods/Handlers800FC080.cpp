#include "game/Message.h"

struct FormatContext;

struct TextFormatter : Message {
    u8* output;
    FormatContext* context;
};

extern "C" {
u8* WriteFormattedMessage(FormatContext*, u8*, const u8*);
const u8* GetLineMessage(u8);
const u8* GetStructureMessage(u8);
u32 GetMessageTokenArgument(const Message*, const u8*, s32);

bool WriteLineMessageToken(TextFormatter* self, const u8* token) {
    u8 index = GetMessageTokenArgument(self, token, 0);
    self->output = WriteFormattedMessage(self->context, self->output, GetLineMessage(index));
    return false;
}

bool WriteStructureMessageToken(TextFormatter* self, const u8* token) {
    u8 index = GetMessageTokenArgument(self, token, 0);
    self->output = WriteFormattedMessage(self->context, self->output, GetStructureMessage(index));
    return false;
}
}
