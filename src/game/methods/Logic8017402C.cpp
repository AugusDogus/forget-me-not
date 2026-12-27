#include "game/Memory.h"
#include "game/Directions.h"
#include "game/Field.h"
#include "game/FishingSession.h"
#include "game/FrameEvents.h"
#include "game/ScreenEffect.h"
#include "game/TaskCallbacks.inl"
#include "game/VectorMath.h"
#include "game/Virtual.h"
#include "game/states/FishingStates.h"

struct FishingCast {
    s32 kind;
    Vec position;
    Vec direction;
    u8 padding[4];
};

struct FishingEvent {
    s32 sender;
    s32 type;
    FishingCast* cast;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    FishingEvent(s32 eventType, FishingCast* args)
        : sender(0x7B7), type(eventType), cast(args), state(0), item(1), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~FishingEvent() {}
};

void* operator new(size_t size, void* storage);

extern "C" {
extern void* gRuntimeState;
#ifndef AWL_HOST
extern u8 lbl_802FC770[0x110];
#endif
s32 SendActorMessage(FishingEvent*);
void ChangeFishingSessionState(FishingStates*, s32);
}

static inline void ResetFishing(FishingData* data) {
    Vec position = {139.71f, 8.79f, 105.23f};
    CopyVector(&data->position, &position);
    data->actor = NULL;
    data->state = 0;
    data->timer = 0;
    data->active = false;
}

static inline void RemoveActor(FishingData* data) {
#ifdef AWL_HOST
    RemoveFishingSessionActor(data);
#else
    if (data->actor) {
        reinterpret_cast<Method1<0x100, 0x58, void, s32>*>(data->actor)->Invoke(-1);
        data->actor = NULL;
    }
#endif
}

extern "C" void EndFishingSession(FishingStates* self) {
    FishingData* data = reinterpret_cast<FishingData*>(self->current);
    if (data->state == 4) {
        ChangeFishingSessionState(self, 5);
    } else {
#ifdef AWL_HOST
        AwlFishingActive() = false;
#else
        Field<bool>(gRuntimeState, 0x3F1) = false;
#endif
        RemoveActor(data);
        ResetFishing(data);
    }
}

extern "C" void ChangeFishingSessionState(FishingStates* self, s32 next) {
    (self->*fishingStatesTable[self->current->state].handlers[1])();
    self->current->state = next;
    (self->*fishingStatesTable[self->current->state].enter)();
}

extern "C" void ResetFishingSession(FishingStates* self) {
    ResetFishing(reinterpret_cast<FishingData*>(self->current));
}

extern "C" s32 PositionPlayerForFishingSession(FishingStates* self) {
    FishingCast cast;
    cast.kind = 1;
    FishingData* data = reinterpret_cast<FishingData*>(self->current);
    CopyVector(&cast.position, &data->position);
    Vec direction = {1.0f, 0.0f, 0.0f};
    CopyVector(&cast.direction, &direction);
    FishingEvent event(0x1F, &cast);
    SendActorMessage(&event);
    return 1;
}

extern "C" void SpawnFishingSessionActor(FishingStates* self) {
    FishingData* data = reinterpret_cast<FishingData*>(self->current);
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
    GXColor black = {0, 0, 0, 255};
    GXColor clear = {0, 0, 0, 0};
    gScreenEffects->fade.Start(black, clear, 1.0f, false, false);
}

static inline void FinishFishing() {
    gClock->running = true;
    FishingEvent event(0x31, NULL);
    SendActorMessage(&event);
}

extern "C" s32 ResumePlayerAfterFishingSetup(FishingStates*) {
    FinishFishing();
    return 1;
}

extern "C" void CleanUpFishingSession(FishingStates* self) {
    FishingData* data = reinterpret_cast<FishingData*>(self->current);
#ifdef AWL_HOST
    AwlFishingActive() = false;
#else
    Field<bool>(gRuntimeState, 0x3F1) = false;
#endif
    RemoveActor(data);
    ResetFishing(data);
    FinishFishing();
    GXColor black = {0, 0, 0, 255};
    GXColor clear = {0, 0, 0, 0};
    gScreenEffects->fade.Start(black, clear, 1.0f, false, false);
}

FishingSession::~FishingSession() {}

Vec FishingStatesNorth = axisNorth;
Vec FishingStatesSouth = axisSouth;
Vec FishingStatesWest = axisWest;
Vec FishingStatesEast = axisEast;

typedef FishingStates Owner;

StateEntry<FishingStates, 3, s32 (FishingStates::*)(), s32 (FishingStates::*)()> fishingStatesTable[] = {
    {&Owner::ResetFishingSession, {&Owner::PollFishingSessionActivation, &Owner::fn_80174288}},
    {&Owner::StartFishingEntryFade, {&Owner::PollFishingEntryFade, &Owner::PositionPlayerForFishingSession}},
    {&Owner::SpawnFishingSessionActor, {&Owner::PollFishingActorFadeIn, &Owner::fn_801745E8}},
    {&Owner::fn_801745F0, {&Owner::EnterActiveFishingSession, &Owner::ResumePlayerAfterFishingSetup}},
    {&Owner::fn_80174714, {&Owner::fn_80174718, &Owner::fn_80174720}},
    {&Owner::StartFishingExitFade, {&Owner::PollFishingExitFade, &Owner::fn_80174810}},
    {&Owner::CleanUpFishingSession, {&Owner::ReturnFishingSessionToIdle, &Owner::fn_801749EC}},
};
