#ifndef GAME_LIGHTING_TASK_H
#define GAME_LIGHTING_TASK_H

#include "game/WorldLighting.h"

struct LightingTask : WorldLighting, Task {
    LightingTask();
    virtual ~LightingTask();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
};

extern "C" void ReleaseDisplayLight(LightHandle**);

// The executable inlines this in LightingTask. The RELs use the exported destructor.
inline WorldLighting::~WorldLighting() {
    for (s32 i = 0; i < 8U; ++i) {
        ReleaseDisplayLight(&handles[i]);
        handles[i] = 0;
    }
}

#endif
