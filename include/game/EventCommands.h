#ifndef GAME_EVENT_COMMANDS_H
#define GAME_EVENT_COMMANDS_H

#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
typedef EventInterpreter EventState;
#else
struct EventState;
#endif

struct EventArgs {
    union Argument {
        s32 integer;
        f32 number;
        const char* string;
    } values[8];
};

#ifdef AWL_HOST
typedef ScriptState CommandStack;
#else
struct CommandStack {
    u8 field00[0x14];
    u32 stringCount;
    const u32* stringOffsets;
    const char* stringData;
    s32 stack[100];
    u8 depth;
    s32 shift;

    void Drop() {
        if (depth) {
            --depth;
        }
    }
};
#endif

extern "C" {
void ReadEventArgs(CommandStack* stack, s32 command, EventArgs* out);
s32 DispatchEventCommand(EventState* event, s32 command, const EventArgs* args);
}

#endif
