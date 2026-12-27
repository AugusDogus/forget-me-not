#ifndef GAME_SCREEN_PROJECTION_H
#define GAME_SCREEN_PROJECTION_H

#include "dolphin/mtx.h"
#include "game/Task.h"

struct ScreenProjection;
extern ScreenProjection* gScreenProjection;

struct ScreenProjection : Task, Singleton<ScreenProjection, &gScreenProjection> {
    ScreenProjection();
    virtual ~ScreenProjection();
    s32 BeginUpdate(u32 events);

    s32 Tick(u32) {
        return 0;
    }

    s32 EndUpdate(u32) {
        return 0;
    }

    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);

    f32 top;
    f32 bottom;
    f32 left;
    f32 right;
    f32 projection[4][4];
    Mtx view;
};

#endif
