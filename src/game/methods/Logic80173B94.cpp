#include "game/Field.h"
#include "game/FishingSession.h"
#include "game/Memory.h"
#include "game/VectorMath.h"
#include "game/Virtual.h"

void* operator new(size_t, void*);

extern "C" {
extern void* gRuntimeState;
u8 lbl_802FC770[sizeof(FishingActor)];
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
    Field<bool>(gRuntimeState, 0x3F1) = false;
    RemoveFishingSessionActor(data);
    ResetFishing(data);
}
}

static inline void RemoveActor(FishingData* data) {
    if (data->actor) {
        reinterpret_cast<Method1<0x100, 0x58, void, s32>*>(data->actor)->Invoke(-1);
        data->actor = 0;
    }
}

static inline void ResumeFishing(FishingData* data) {
    Field<bool>(gRuntimeState, 0x3F1) = true;
    if (data->actor) {
        RemoveActor(data);
    }
    data->actor = new (lbl_802FC770) FishingActor;
    gTasks->Register(data->actor, 0x3002);
    data->active = true;
}

FishingSession::FishingSession()
    : Singleton<FishingSession, &gFishingSession>(this),
      data(&Field<FishingData>(gRuntimeState, 0x50)) {
    if (Field<bool>(gRuntimeState, 0x3F1) && data->state == 4) {
        ResumeFishing(data);
    }
}

FishingData::FishingData() { InitializeFishingData(this); }

FishingData::~FishingData() { ClearFishingData(this); }
