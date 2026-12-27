#include "dolphin/types.h"

struct DialogueArguments {
    u8 data[0x68];
    const u8* strings[8];
    s32 numbers[8];
    u32 arguments[8];
};

extern "C" {
void SetDialogueString(DialogueArguments* dialog, s32 index, const u8* text) {
    dialog->strings[index] = text;
}

void SetDialogueNumber(DialogueArguments* dialog, s32 index, s32 number) {
    dialog->numbers[index] = number;
}

void SetDialogueArgument(DialogueArguments* dialog, s32 index, u32 argument) {
    dialog->arguments[index] = argument;
}
}
