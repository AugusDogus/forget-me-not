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
#ifdef AWL_HOST
    Task* actor;
#else
    FishingActor* actor;
#endif
    s16 state;
    s16 timer;
    bool active;

    FishingData();
    virtual ~FishingData();
};

#ifdef AWL_HOST
FishingData& AwlFishingData();
bool& AwlFishingActive();
Task* AwlCreateFishingView();
extern "C" void RemoveFishingSessionActor(FishingData*);
#endif

struct FishingSession;
extern FishingSession* gFishingSession;

#ifdef AWL_HOST
#include "game/states/FishingStates.h"

struct FishingSession : FishingStates, Singleton<FishingSession, &gFishingSession> {
#else
struct FishingSession : Task, Singleton<FishingSession, &gFishingSession> {
#endif
    FishingSession();
    virtual ~FishingSession();
    virtual s32 BeginUpdate(u32 events);
#ifndef AWL_HOST
    FishingData* data;
#endif
};

#endif
