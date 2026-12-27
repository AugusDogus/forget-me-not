#include "game/Field.h"
#include "game/FishingSession.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#include "game/Virtual.h"

void* operator new(size_t, void*);

extern "C" {
extern void* gRuntimeState;
#ifndef AWL_HOST
u8 lbl_802FC770[sizeof(FishingActor)];
#endif
void RemoveFishingSessionActor(FishingData*);

static inline void ResetFishing(FishingData* data) {
    Vec position = {139.71f, 8.79f, 105.23f};
    CopyVector(&data->position, &position);
    data->actor = 0;
    data->state = 0;
    data->timer = 0;
    data->active = false;
}

void InitializeFishingData(FishingData* data) {
    ResetFishing(data);
}

void ClearFishingData(FishingData* data) {
#ifdef AWL_HOST
    AwlFishingActive() = false;
#else
    Field<bool>(gRuntimeState, 0x3F1) = false;
#endif
    RemoveFishingSessionActor(data);
    ResetFishing(data);
}
}

static inline void RemoveActor(FishingData* data) {
#ifdef AWL_HOST
    RemoveFishingSessionActor(data);
#else
    if (data->actor) {
        reinterpret_cast<Method1<0x100, 0x58, void, s32>*>(data->actor)->Invoke(-1);
        data->actor = 0;
    }
#endif
}

static inline void ResumeFishing(FishingData* data) {
#ifdef AWL_HOST
    AwlFishingActive() = true;
#else
    Field<bool>(gRuntimeState, 0x3F1) = true;
#endif
    if (data->actor) {
        RemoveActor(data);
    }
#ifdef AWL_HOST
    data->actor = AwlCreateFishingView();
#else
    data->actor = new (lbl_802FC770) FishingActor;
#endif
    gTasks->Register(data->actor, 0x3002);
    data->active = true;
}

FishingSession::FishingSession()
#ifdef AWL_HOST
    : Singleton<FishingSession, &gFishingSession>(this) {
    current = &AwlFishingData();
    if (AwlFishingActive() && current->state == 4) {
        ResumeFishing(current);
#else
    : Singleton<FishingSession, &gFishingSession>(this),
      data(&Field<FishingData>(gRuntimeState, 0x50)) {
    if (Field<bool>(gRuntimeState, 0x3F1) && data->state == 4) {
        ResumeFishing(data);
#endif
    }
}

FishingData::FishingData() { InitializeFishingData(this); }

FishingData::~FishingData() { ClearFishingData(this); }
