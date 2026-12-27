#include "game/Field.h"
#include "game/Virtual.h"
#include "game/Camera.h"
#ifdef AWL_HOST
#include "game/EventCharacter.h"
#include "game/ScreenProjection.h"
#endif
#include "dolphin/gx/GXTransform.h"

struct MenuIcon;
struct GplInstance;
struct MotionSequence;
#ifdef AWL_HOST
typedef Cast::Model EventModel;
#else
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
#endif
typedef Method0<0x10, 0x50, s32> ScreenDraw;
#ifdef AWL_HOST
typedef Task CameraDraw;
#else
typedef Method0<0x100, 0x68, s32> CameraDraw;
#endif

extern "C" {
void SetActorDisplayHeldItem(EventModel*, GplInstance*);
#ifdef AWL_HOST
void SetEventActorAttachment(Cast::Actor*, s32, ActorModel*);
#else
void SetEventActorItemModel(void*, s32);
void SetEventActorAttachment(void*, u32, u32);
s32 EnterEventActorState(void*, s32);
#endif
void ConstructMenuIconPanel(MenuIcon*, f32);
void SetCameraView(Camera*, MtxPtr);
void ClearMotionChildAttachment(MotionSequence*);
void BuildOrthographicMatrix(f32 [4][4], f32, f32, f32, f32, f32, f32);
extern Camera* gCameraAlias;

#ifdef AWL_HOST
void StartEventActorClip(Cast::Actor* actor, s32 clip) {
    actor->suppress = false;
    actor->Enter(4);
    actor->PlayClip(clip);
}

void SetEventActorHeldItem(Cast::Actor* actor, s32 item) {
    actor->SetItem(item);
    SetEventActorAttachment(actor, 0, NULL);
    if (!actor->item) {
        ClearMotionChildAttachment(&actor->model->playback);
        actor->Play(0, 1.0f);
        return;
    }
    SetActorDisplayHeldItem(actor->model, actor->held);
}
#else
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
#endif

void ConstructDefaultMenuIconPanel(MenuIcon* panel) {
    ConstructMenuIconPanel(panel, 500.0f);
}

s32 DispatchShortcutDraw(void* task) {
    ScreenDraw* owner = Field<ScreenDraw*>(task, 0x18);
    return owner->Invoke();
}

#ifdef AWL_HOST
s32 DispatchFieldCameraDraw(CameraDraw* camera, u32 events) {
    return camera->LateUpdate(events);
}
#else
s32 DispatchFieldCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}
#endif

#ifndef AWL_HOST
struct ScreenProjection {
    u8 field00[0x5C];
    f32 projection[4][4];
    Mtx view;
};
#endif

s32 ApplyScreenProjection(ScreenProjection* screen) {
    SetCameraView(gCameraAlias, screen->view);
#ifdef AWL_HOST
    BuildOrthographicMatrix(screen->projection, screen->top, screen->bottom, screen->left, screen->right,
                            0.0f, -1024.0f);
#else
    BuildOrthographicMatrix(screen->projection, Field<f32>(screen, 0x4C), Field<f32>(screen, 0x50),
                            Field<f32>(screen, 0x54), Field<f32>(screen, 0x58), 0.0f, -1024.0f);
#endif
    GXSetProjection(screen->projection, GX_ORTHOGRAPHIC);
    return 0;
}

#ifdef AWL_HOST
s32 DispatchScreenProjectionDraw(ScreenProjection* screen, u32 events) {
    return screen->LateUpdate(events);
}
#else
s32 DispatchScreenProjectionDraw(ScreenDraw* screen) {
    return screen->Invoke();
}
#endif

#ifdef AWL_HOST
s32 DispatchFocusCameraDraw(CameraDraw* camera, u32 events) {
    return camera->LateUpdate(events);
}
#else
s32 DispatchFocusCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}
#endif

#ifdef AWL_HOST
s32 DispatchPanCameraDraw(CameraDraw* camera, u32 events) {
    return camera->LateUpdate(events);
}
#else
s32 DispatchPanCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}
#endif

#ifdef AWL_HOST
s32 DispatchRoomCameraDraw(CameraDraw* camera, u32 events) {
    return camera->LateUpdate(events);
}
#else
s32 DispatchRoomCameraDraw(CameraDraw* camera) {
    return camera->Invoke();
}
#endif
}

#include "game/AnimalCare.h"
#include "game/SaveDataManager.h"
#include "game/FieldActor.h"
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/AnimalRecord.h"
#else
struct AnimalActor : PositionedActor, ListNode<AnimalActor> {
    virtual ~AnimalActor();
    u8 removed;
    u8 hidden;
    u8 disabled;
};

struct AnimalData;
typedef StateEvent AnimalMessage;
#endif

extern "C" {
u8 IsBarnActorId(s32);
#ifdef AWL_HOST
void RemoveAnimalFromBarn(FeedBarn*, s32);
#else
void RemoveAnimalFromBarn(Barn*, s32);
extern u8* gSaveGame;
#endif
void RemoveAnimalRecord(AnimalData*, s32);

s32 HandleAnimalLifecycleEvent(AnimalActor* actor, AnimalMessage* event, s32 id) {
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
#ifdef AWL_HOST
            RemoveAnimalFromBarn(&gSaveGame->barn, id);
        }
        RemoveAnimalRecord(&gSaveGame->animals, id);
#else
            RemoveAnimalFromBarn(&Field<Barn>(gSaveGame, 0x123D0), id);
        }
        RemoveAnimalRecord(&Field<AnimalData>(gSaveGame, 0x27E60), id);
#endif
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
#ifdef AWL_HOST
    // Keep the original 24-byte records, including zeroed alignment gaps.
    Barn::Stall records[8];
    if (stream->mode == SaveStream::Write) {
        for (u32 i = 0; i < 8; ++i) {
            records[i] = stalls[i];
            for (u32 j = 0; j < 3; ++j) {
                records[i].field05[j] = records[i].field0D[j] = 0;
            }
        }
    }
    stream->Transfer(records, sizeof(records));
    if (stream->mode == SaveStream::Read) {
        for (u32 i = 0; i < 8; ++i) {
            Barn::Stall& stall = records[i];
            if (stall.count <= 2) continue;
            // Earlier saves could leave count unset in stalls without a trough.
            if (stall.animal != -1 && stall.mode != 3) {
                stream->Reject();
                return;
            }
            stall.count = 0;
        }
        for (u32 i = 0; i < 8; ++i) stalls[i] = records[i];
    }
#else
    stream->Transfer(stalls, sizeof(stalls));
#endif
}

void CoopFeed::Transfer(void* out) {
    static_cast<SaveStream*>(out)->Transfer(&feed.value, sizeof(feed.value));
}

void EggIncubator::Transfer(void* out) {
    SaveStream* stream = static_cast<SaveStream*>(out);
    stream->TransferInt(reinterpret_cast<s32*>(&deadline.ticks));
    stream->Transfer(&active, sizeof(active));
}
