#include "game/Field.h"
#include "game/Virtual.h"
#include "game/Camera.h"
#include "dolphin/gx/GXTransform.h"

struct MenuIcon;
struct GplInstance;
struct MotionSequence;
struct EventModel;
struct ActorModel;

struct EventActorDisplay {
    EventModel* model;
    f32 speed;
    s32 item;
    u32 attachment;
    GplInstance* held;
    ActorModel* carriedModel;
    Vec* carrierPosition;
    u8 fieldF0;
    u8 motionOverride;
};

typedef Method1<0x10, 0xB0, void, s32> EventClipPlayer;
typedef Method2<0x10, 0x88, void, s32, f32> EventMotionPlayer;
typedef Method0<0x10, 0x50, s32> ScreenDraw;
typedef Method0<0x100, 0x68, s32> CameraDraw;

extern "C" {
void SetActorDisplayHeldItem(EventModel*, GplInstance*);
void SetEventActorItemModel(void*, s32);
void SetEventActorAttachment(void*, u32, u32);
s32 EnterEventActorState(void*, s32);
void ConstructMenuIconPanel(MenuIcon*, f32);
void SetCameraView(Camera*, MtxPtr);
void ClearMotionChildAttachment(MotionSequence*);
void BuildOrthographicMatrix(f32 [4][4], f32, f32, f32, f32, f32, f32);
extern Camera* gCameraAlias;

void StartEventActorClip(EventClipPlayer* actor, s32 clip) {
    Field<EventActorDisplay>(actor, 0xD4).motionOverride = 0;
    EnterEventActorState(actor, 4);
    actor->Invoke(clip);
}

void SetEventActorHeldItem(EventMotionPlayer* actor, s32 item) {
    SetEventActorItemModel(actor, item);
    SetEventActorAttachment(actor, 0, 0);
    EventActorDisplay& display = Field<EventActorDisplay>(actor, 0xD4);
    if (!display.item) {
        ClearMotionChildAttachment(&Field<MotionSequence>(display.model, 0x54));
        actor->Invoke(0, 1.0f);
        return;
    }
    SetActorDisplayHeldItem(display.model, display.held);
}

void ConstructDefaultMenuIconPanel(MenuIcon* panel) {
    ConstructMenuIconPanel(panel, 500.0f);
}

s32 DispatchShortcutDraw(void* task) {
    ScreenDraw* owner = Field<ScreenDraw*>(task, 0x18);
    return owner->Invoke();
}

s32 DispatchFieldCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}

struct ScreenProjection {
    u8 field00[0x5C];
    f32 projection[4][4];
    Mtx view;
};

s32 ApplyScreenProjection(ScreenProjection* screen) {
    SetCameraView(gCameraAlias, screen->view);
    BuildOrthographicMatrix(screen->projection, Field<f32>(screen, 0x4C), Field<f32>(screen, 0x50),
                            Field<f32>(screen, 0x54), Field<f32>(screen, 0x58), 0.0f, -1024.0f);
    GXSetProjection(screen->projection, GX_ORTHOGRAPHIC);
    return 0;
}

s32 DispatchScreenProjectionDraw(ScreenDraw* screen) {
    return screen->Invoke();
}

s32 DispatchFocusCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}

s32 DispatchPanCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}

s32 DispatchRoomCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}
}

#include "game/AnimalCare.h"
#include "game/SaveDataManager.h"
#include "game/FieldActor.h"
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"
#include "game/State.h"

struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    virtual ~AnimalActor();
    u8 removed;
    u8 hidden;
    u8 disabled;
};

struct AnimalData;

extern "C" {
u8 IsBarnActorId(s32);
void RemoveAnimalFromBarn(Barn*, s32);
void RemoveAnimalRecord(AnimalData*, s32);
extern u8* gSaveGame;

s32 HandleAnimalLifecycleEvent(AnimalActor* actor, StateEvent* event, s32 id) {
    switch (event->kind) {
    case 42:
        delete actor;
        return 0;
    case 41:
        if (id == -1) {
            actor->hidden = true;
            return 0;
        }
        return 3;
    case 40:
        actor->removed = true;
        if (IsBarnActorId(id)) {
            RemoveAnimalFromBarn(&Field<Barn>(gSaveGame, 0x123D0), id);
        }
        RemoveAnimalRecord(&Field<AnimalData>(gSaveGame, 0x27E60), id);
        return 0;
    case 38:
        actor->disabled = true;
        return 0;
    default:
        return 3;
    }
}
}

void FeedBarn::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->Transfer(&feed.value, sizeof(feed.value));
    stream->Transfer(stalls, sizeof(stalls));
}

void CoopFeed::Transfer(void* out) {
    static_cast<SaveStream*>(out)->Transfer(&feed.value, sizeof(feed.value));
}

void EggIncubator::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->TransferInt(reinterpret_cast<s32*>(&deadline.ticks));
    stream->Transfer(&active, sizeof(active));
}
