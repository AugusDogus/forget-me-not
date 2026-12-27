#ifndef GAME_SCREEN_H
#define GAME_SCREEN_H

#include "dolphin/gx.h"
#ifdef AWL_HOST
#include "game/List.h"
struct SkySample;
#endif

class Screen;
extern Screen* gScreen;

class Screen {
public:
    Screen();

    void Init();
    void BeginFrame();
    void SetDrawSync();
    void ReadDrawSync(u32);
    void UpdateFrameBuffer();
    void SetClearColor(u8 red, u8 green, u8 blue, u8 alpha);
    void SetClearZ(u32 depth);
    void GetProjection();
    void SetProjection();
    void UpdateViewport(float nearZ, float farZ);
    void UpdateViewport();
    void Scissor();

    void* frameBuffers[2];
    void* drawBuffer;
    void* fifoBuffer;
    GXFifoObj* fifo;
    GXColor clearColor;
    u32 clearDepth;
    GXRenderModeObj* mode;
    GXRenderModeObj adjusted;
    u16 drawToken;
    float projection[7];

    // Work queued for processing after GX reaches the sync token.
    struct Queue {
#ifdef AWL_HOST
        IntrusiveList<SkySample> requests;
#else
        u8 storage[0x30];
#endif
    } queue;
};

#endif
