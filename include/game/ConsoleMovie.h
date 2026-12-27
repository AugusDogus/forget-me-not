#ifndef GAME_CONSOLEMOVIE_H
#define GAME_CONSOLEMOVIE_H

#include "dolphin/gx/GXStruct.h"
#include "game/Task.h"

namespace ConsoleMovie {
struct Transition {
    s32 scene;
    s32 mode;
    s32 field08;
    s32 arg0, arg1, arg2;

    Transition() : scene(0x20), mode(0x20), field08(0) {
        arg0 = arg1 = arg2 = 0;
    }
};

struct Movie : Task {
    Movie();
    virtual ~Movie();
    virtual s32 BeginUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 BeginFadeIn();
    virtual s32 StartPlayback();
    virtual s32 WaitFadeIn();
    virtual s32 BeginPlayback();
    virtual s32 WaitPlayback();
    virtual s32 BeginFadeOut();
    virtual s32 WaitFadeOut();
    virtual s32 Finish();

    u8* buffer;
    GXRenderModeObj renderMode;
    s32 x, y;
    s32 offsetX, offsetY;
    s32 width, height;
    s32 state;
    Transition next;
    bool finished;
    bool playing;
    bool flagC2;
};

struct Dream : Movie {
    Dream();
    virtual ~Dream();
    virtual s32 StartPlayback();
    virtual s32 BeginFadeOut();
    virtual s32 Finish();
};

struct StaffRoll : Movie {
    StaffRoll();
    virtual ~StaffRoll();
    virtual s32 StartPlayback();
    virtual s32 WaitPlayback();
    virtual s32 BeginFadeOut();
    virtual s32 WaitFadeOut();
    virtual s32 Finish();
    s32 delay;
};

extern "C" void PrepareConsoleMovie(Movie*, const char* path, s32 loop);
} // namespace ConsoleMovie

#endif
