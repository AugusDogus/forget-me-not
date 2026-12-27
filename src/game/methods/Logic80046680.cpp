#include "game/CookingData.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Room.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/PlayerFields.h"
#include "game/SaveGame.h"
typedef PlayerActor PlayerActionState;
#define DIG_PLAYBACK(self) PLAYER_PLAYBACK(self)
#else
#define DIG_PLAYBACK(self) ((self)->model + 0x54)

struct SavedActors {
    u8 data[0x29C78];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    void SetPosition(s32 room, const Vec* position) {
        rooms[0] = room;
        CopyVector(&positions[0], position);
    }
};
#endif

extern "C" {
#ifdef AWL_HOST
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
void PlayActorMotionSequence(ResidentSlot*, const MotionStep*);
u8 IsCurrentMotionFinished(const MotionSequence*);
s32 RequiresMotionCompletion(const MotionSequence*);
void SetMotionChildObject(MotionSequence*, GplInstance*);
#else
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
void SetMotionChildObject(s32, s32);
extern void* gEventManager;
extern SavedActors* gSaveGame;
#endif
f32 UpdatePlayerMovement(void*, s32*, s32*, Vec*, Vec*);
void RefreshPlayerHeldItemModel(void*);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
u8 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
s32 TryStartEventById(void*, s32, s32, s32);
extern SceneController* gSceneController;
extern u32 padCopyStatus[];
}

namespace {
#ifndef AWL_HOST
struct Status {
    u8 data[0x144];
    s32 item;
    s32 carried;
};

struct PlayerActionState {
    u8 data[0x58];
    Vec direction;
    u8 data64[0xBC - 0x64];
    s32 model;
    u8 animation[0x135C - 0xC0];
    Status* status;
    u8 data1360[0x1384 - 0x1360];
    u32 events;
    s32 target;
    s32 kind;
    u8 data1390[0x1454 - 0x1390];
    s32 primary;
};
#endif

inline void SetResult(PlayerActionState* self, CookingData* cooking) {
    self->status->item = cooking->Result();
    RefreshPlayerHeldItemModel(self);
    SetMotionChildObject(DIG_PLAYBACK(self), self->primary);
}
} // namespace

extern "C" {
void EnterWelcomushDestination(PlayerActionState*, StateEvent*) {
    if (!gScreenEffects->fade.IsFading()) {
        gScreenEffects->Stop(2);
        MapChangePoint point(0x16);
        SceneController* scene = gSceneController;
        scene->Request(6, point.Room(), false);
#ifdef AWL_HOST
        gSaveGame->rooms[0] = point.Room();
        CopyVector(&gSaveGame->positions[0], &point.record->position);
#else
        gSaveGame->SetPosition(point.Room(), &point.record->position);
#endif
        CopyVector(gSaveGame->directions, &point.record->direction);
    }
}

void AdvancePlayerCooking(PlayerActionState* self, StateEvent*) {
    CookingData* cooking = gCooking;
#ifdef AWL_HOST
    bool idle = gEventManager->script.Idle();
#else
    bool idle = Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0;
#endif
    if (idle) {
        s32 animation;
        if (cooking->NextStep(&animation)) {
            if (animation == 0x5C) {
                SetResult(self, cooking);
            }
            void* manager = gEventManager;
            switch (animation) {
            case 0x58:
                TryStartEventById(manager, 0x191, 0, 0);
                break;
            case 0x59:
                TryStartEventById(manager, 0x191, 1, 0);
                break;
            case 0x5A:
                TryStartEventById(manager, 0x191, 2, 0);
                break;
            case 0x5B:
                TryStartEventById(manager, 0x191, 3, 0);
                break;
            case 0x5C:
                TryStartEventById(manager, 0x191, 4, 0);
                break;
            }
        } else {
            SetResult(self, cooking);
#ifdef AWL_HOST
            PlayActorMotionSequence(self->display, SelectPlayerActionMotion(&self->animation, 0,
                                    self->targetId.kind, self->status->item, 0, 4, 0));
#else
            PlayActorMotionSequence(self->model,
                        SelectPlayerActionMotion(self->animation, 0, self->kind, self->status->item, 0, 4, 0));
#endif
            Vec direction = {0.0f, 0.0f, -1.0f};
            CopyVector(&self->direction, &direction);
            CopyVector(gSaveGame->directions, &direction);
            ChangePlayerState(self, 0);
            gClock->running = true;
        }
    }
}

void HandleDigsitePlayerInput(PlayerActionState*);

void UpdateDigsitePlayerMovement(PlayerActionState* self, StateEvent*) {
    if (IsCurrentMotionFinished(DIG_PLAYBACK(self)) || !RequiresMotionCompletion(DIG_PLAYBACK(self))) {
        if (IsCurrentMotionFinished(DIG_PLAYBACK(self)) || 0.0f != UpdatePlayerMovement(self, NULL, NULL, NULL, NULL)) {
            ChangePlayerState(self, 1);
        } else {
            HandleDigsitePlayerInput(self);
        }
    }
}

void HandleDigsitePlayerInput(PlayerActionState* self) {
    if (self->events & 0x800) {
        return;
    }
    if (TryEnterPlayerConditionState(self, self->status->carried ? 0x1F : 0x21, 0x1B,
                    self->status->carried ? 0x23 : 0x25, self->status->carried ? 0x1C : 0x1E,
                    self->status->carried ? 0x1C : 0x1E, 0x1B, 0x1B)) {
        return;
    }
    if (padCopyStatus[2] & 0x1000) {
        StopPlayerMovement(self, 1);
        ChangePlayerState(self, 0xE0);
    }
}
}
