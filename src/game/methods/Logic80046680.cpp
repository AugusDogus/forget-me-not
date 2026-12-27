#include "game/CookingData.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Room.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "game/VectorMath.h"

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

extern "C" {
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
f32 UpdatePlayerMovement(void*, s32*, s32*, Vec*, Vec*);
void RefreshPlayerHeldItemModel(void*);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
u8 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
s32 TryStartEventById(void*, s32, s32, s32);
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
void SetMotionChildObject(s32, s32);
extern void* gEventManager;
extern SavedActors* gSaveGame;
extern SceneController* gSceneController;
extern u32 padCopyStatus[];
}

namespace {
struct Status {
    u8 data[0x144];
    s32 item;
    s32 carried;
};

struct ActionState {
    u8 data[0x58];
    Vec facing;
    u8 data64[0xBC - 0x64];
    s32 model;
    u8 animation[0x135C - 0xC0];
    Status* status;
    u8 data1360[0x1384 - 0x1360];
    u32 flags;
    s32 target;
    s32 kind;
    u8 data1390[0x1454 - 0x1390];
    s32 motion;
};

inline void SetResult(ActionState* self, CookingData* cooking) {
    self->status->item = cooking->Result();
    RefreshPlayerHeldItemModel(self);
    SetMotionChildObject(self->model + 0x54, self->motion);
}
} // namespace

extern "C" {
void EnterWelcomushDestination(ActionState*, StateEvent*) {
    if (!gScreenEffects->fade.IsFading()) {
        gScreenEffects->Stop(2);
        MapChangePoint point(0x16);
        SceneController* scene = gSceneController;
        scene->Request(6, point.Room(), false);
        gSaveGame->SetPosition(point.Room(), &point.record->position);
        CopyVector(gSaveGame->directions, &point.record->direction);
    }
}

void AdvancePlayerCooking(ActionState* self, StateEvent*) {
    CookingData* cooking = gCooking;
    bool idle = Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0;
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
            PlayActorMotionSequence(self->model,
                        SelectPlayerActionMotion(self->animation, 0, self->kind, self->status->item, 0, 4, 0));
            Vec direction = {0.0f, 0.0f, -1.0f};
            CopyVector(&self->facing, &direction);
            CopyVector(gSaveGame->directions, &direction);
            ChangePlayerState(self, 0);
            gClock->running = true;
        }
    }
}

void HandleDigsitePlayerInput(ActionState*);

void UpdateDigsitePlayerMovement(ActionState* self, StateEvent*) {
    if (IsCurrentMotionFinished(self->model + 0x54) || !RequiresMotionCompletion(self->model + 0x54)) {
        if (IsCurrentMotionFinished(self->model + 0x54) || 0.0f != UpdatePlayerMovement(self, NULL, NULL, NULL, NULL)) {
            ChangePlayerState(self, 1);
        } else {
            HandleDigsitePlayerInput(self);
        }
    }
}

void HandleDigsitePlayerInput(ActionState* self) {
    if (self->flags & 0x800) {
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
