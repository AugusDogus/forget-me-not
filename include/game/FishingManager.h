#ifndef GAME_FISHING_MANAGER_H
#define GAME_FISHING_MANAGER_H

#include "game/FishingMotion.h"
#include "game/FishingTask.h"
#include "game/OrbitCamera.h"

struct FocusView;
extern FocusView* gFocusView;

struct FocusView : OrbitView, Task, Singleton<FocusView, &gFocusView> {
    FocusView();
    virtual ~FocusView();
    s32 BeginUpdate(u32 events);
    s32 Tick(u32) { return 0; }
    s32 EndUpdate(u32) { return 0; }
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);

    s32 mode;
    Vec target, rotation, offset, direction;
};

extern FishingManager* gFishingManager;

struct FishingManager : Task, Singleton<FishingManager, &gFishingManager> {
    FishingManager();
    virtual ~FishingManager();
    virtual s32 BeginUpdate(u32 events);

    FocusView* view;
    FishingTask* fish;
    FishingCatch cast;
    Vec direction;
    FishingCatch::State state;
    s32 timer;
    bool enabled;

    void Reset();
};

#endif
