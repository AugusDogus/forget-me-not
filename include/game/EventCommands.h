#ifndef GAME_EVENT_COMMANDS_H
#define GAME_EVENT_COMMANDS_H

#include "dolphin/types.h"

struct EventState;

struct EventArgs {
    union Argument {
        s32 integer;
        f32 number;
        const char* string;
    } values[8];
};

struct CommandStack {
    u8 field00[0x14];
    u32 lastString;
    const u32* offsets;
    const char* text;
    s32 words[100];
    u8 depth;
    s32 shift;

    void Pop() {
        if (depth) {
            --depth;
        }
    }
};

extern "C" {
void ReadEventArgs(CommandStack* stack, s32 command, EventArgs* out);
s32 DispatchEventCommand(EventState* event, s32 command, const EventArgs* args);
}

#endif
