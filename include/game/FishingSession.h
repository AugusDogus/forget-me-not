#ifndef GAME_FISHING_SESSION_H
#define GAME_FISHING_SESSION_H

#include "dolphin/mtx.h"
#include "game/Task.h"

struct FishingActorBase {
    u8 data[0xB4];
};

struct FishingActor : FishingActorBase, Task {
    FishingActor();
    virtual s32 BeginUpdate(u32);
    u8 data104[0xC];
};

struct FishingData {
    Vec position;
    FishingActor* actor;
    s16 state;
    s16 timer;
    bool active;

    FishingData();
    virtual ~FishingData();
};

struct FishingSession;
extern FishingSession* gFishingSession;

struct FishingSession : Task, Singleton<FishingSession, &gFishingSession> {
    FishingSession();
    virtual ~FishingSession();
    virtual s32 BeginUpdate(u32 events);
    FishingData* data;
};

#endif
