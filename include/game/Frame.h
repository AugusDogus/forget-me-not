#ifndef GAME_FRAME_H
#define GAME_FRAME_H

#include "dolphin/types.h"

typedef void (*FrameCallback)();

void SetFrameCallback(FrameCallback callback);
FrameCallback GetFrameCallback();

u32 GetFrameCount();
u32 GetFrameTime();
void AdvanceFrame();
void SetFrameInterval(u32 interval);

#endif
