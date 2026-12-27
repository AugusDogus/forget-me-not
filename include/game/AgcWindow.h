#ifndef GAME_AGC_WINDOW_H
#define GAME_AGC_WINDOW_H

#include "game/Agc.h"

struct WindowTimer {
    u32 current, end, start, duration;
};

enum WindowState { Opening, Closing, Open, Closed };

struct AgcWindow {
    virtual ~AgcWindow();
    virtual void Draw(Agc* atlas);

    f32 left, top, width, height, depth;
    u32 color;
    u32 root;
    WindowState state;
    u8 alignment;
    bool visible;
    WindowTimer timer;
};

#endif
