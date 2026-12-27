#ifndef GAME_SHADOW_MANAGER_H
#define GAME_SHADOW_MANAGER_H

#include "game/ShadowCamera.h"
#include "game/Task.h"

extern ShadowManager* gShadowManager;

struct ShadowManager : DrawTask, Singleton<ShadowManager, &gShadowManager> {
    ShadowManager();
    virtual ~ShadowManager();
    virtual s32 Draw(u32);
};

namespace ShadowPasses {
struct Pass40 : DrawTask {
    virtual ~Pass40();
    s32 Draw(u32);
};

struct Pass50 : DrawTask {
    virtual ~Pass50();
    s32 Draw(u32);
};

struct Pass20 : DrawTask {
    virtual ~Pass20();
    s32 Draw(u32);
};
} // namespace ShadowPasses

extern "C" {
void PrepareShadowPasses(ShadowManager*, const Mtx view, const Vec& direction, const Vec& vertical,
                         f32 strength);
void ReleaseShadowResources(ShadowManager*);
}

#endif
