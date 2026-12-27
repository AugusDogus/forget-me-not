#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/MessagePlayer.h"
typedef ConversationWindow DialogueArguments;
#else
struct DialogueArguments {
    u8 data[0x68];
    const u8* strings[8];
    s32 numbers[8];
    u32 arguments[8];
};
#endif

extern "C" {
void SetDialogueString(DialogueArguments* dialog, s32 index, const u8* text) {
#ifdef AWL_HOST
    dialog->dialog.formatter.strings[index] = text;
#else
    dialog->strings[index] = text;
#endif
}

void SetDialogueNumber(DialogueArguments* dialog, s32 index, s32 number) {
#ifdef AWL_HOST
    dialog->dialog.formatter.numbers[index] = number;
#else
    dialog->numbers[index] = number;
#endif
}

void SetDialogueArgument(DialogueArguments* dialog, s32 index, u32 argument) {
#ifdef AWL_HOST
    dialog->dialog.formatter.arguments[index] = argument;
#else
    dialog->arguments[index] = argument;
#endif
}
}
