#include "game/Field.h"
#include "game/State.h"
#include "wlp0/states/SceneBoard.h"

#ifdef AWL_HOST
#include "wlp0/BoardDisplay.h"

static s32 UpdateBoardResults(SceneBoard* self, s32 overlay) {
    if (self->step == 0) {
        if (self->timer < 20) {
            ++self->timer;
        } else {
            EnterBoardDisplayState(self->display, overlay);
            ++self->step;
        }
    } else if (self->display->state == 0) {
        self->Enter(13);
    }
    return 0;
}

extern "C" s32 UpdateBoardTimeout(SceneBoard* self) { return UpdateBoardResults(self, 4); }
extern "C" s32 UpdateFullBoardResults(SceneBoard* self) { return UpdateBoardResults(self, 5); }
#else
extern "C" {
void EnterBoardDisplayState(void*, s32);
extern void* gBoardConsole;

s32 UpdateBoardTimeout(SceneBoard* self) {
    s32 value;
    u32 value2;

    value = Field<s32>(self, 0x28);
    switch (value) {
    case 0:
        value2 = Field<u32>(self, 0x2C);
        if (value2 < 0x14U) {
            Field<u32>(self, 0x2C) = (u32)(value2 + 1);
        } else {
            EnterBoardDisplayState(gBoardConsole, 4);
            Field<s32>(self, 0x28) = (s32)(Field<s32>(self, 0x28) + 1);
        }
        break;
    case 1:
        if (Field<s32>(gBoardConsole, 0x4C) == 0) {
            self->state = 0xD;
            (self->*sceneBoardTable[self->state].enter)();
            Field<s32>(self, 0x1C) = self->state;
        }
        break;
    }
    return 0;
}

s32 UpdateFullBoardResults(SceneBoard* self) {
    s32 value;
    u32 value2;

    value = Field<s32>(self, 0x28);
    switch (value) {
    case 0:
        value2 = Field<u32>(self, 0x2C);
        if (value2 < 0x14U) {
            Field<u32>(self, 0x2C) = (u32)(value2 + 1);
        } else {
            EnterBoardDisplayState(gBoardConsole, 5);
            Field<s32>(self, 0x28) = (s32)(Field<s32>(self, 0x28) + 1);
        }
        break;
    case 1:
        if (Field<s32>(gBoardConsole, 0x4C) == 0) {
            self->state = 0xD;
            (self->*sceneBoardTable[self->state].enter)();
            Field<s32>(self, 0x1C) = self->state;
        }
        break;
    }
    return 0;
}
}
#endif
