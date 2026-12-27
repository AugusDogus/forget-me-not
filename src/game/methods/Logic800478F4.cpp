#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#include "game/RoomActors.h"
#include "game/Rucksack.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "game/VectorMath.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

struct ActionPoint {
    u8 data[0x54];
    Vec position;
    s32 index;
    u8 data64[0x7C - 0x64];
    Vec direction;
};

struct MessageState {
    u8 data[0x48];
    s32 active;
    u8 data4C[0x1C0 - 0x4C];
    s32 response;
};

extern "C" {
s32 SetActorPosition(void*, void*);
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
f32 UpdatePlayerMovement(void*, s32*, s32*, Vec*, Vec*);
void RefreshPlayerHeldItemModel(void*);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
void TryStowHeldItem(void*, s32);
u8 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
void SetActorDisplayHeldItem(s32, s32);
s32 TryOpenDialogueWindow(MessageState*, s32, s32, s32, s32, s32, s32, s32);
void HideFishingActor(ActionPoint*);
void SetFishingCatchView(ActionPoint*);
void ShowFishingCatchMessage(ActionPoint*);
s32 GetFishingCatchItem(ActionPoint*);
void ActivateFishingSession(void*);
void EndFishingSession(void*);
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
extern u32 padCopyStatus[];
extern ActionPoint* gFishingManager;
extern void* gRuntimeState;
extern void* gFishingSessionAlias;
extern MessageState* gDialogTask;
extern u8* gSaveGame;
extern GXColor lbl_8034CC98;
extern GXColor lbl_8034CCA0;
extern GXColor lbl_8034A32C;
extern GXColor lbl_8034A338;
}

namespace {
inline MessageState* CurrentMessage() {
    return gDialogTask;
}

struct ActionState {
    u8 data[0x4C];
    Vec position;
    Vec facing;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 animation[0x135C - 0xC0];
    PlayerCommands::Status* status;
    u8 data1360[0x1384 - 0x1360];
    u32 flags;
    s32 target;
    s32 kind;
    u8 data1390[0x1454 - 0x1390];
    s32 motion;
};
} // namespace

extern "C" {
void ResolvePlayerDigResult(ActionState* self, StateEvent*) {
    if (IsCurrentMotionFinished(self->model + 0x54)) {
        if (Field<s32>(gSaveGame, 0x14D28)) {
            ChangePlayerState(self, 0xDC);
        } else {
            ChangePlayerState(self, 0xDF);
        }
        TargetEvent event(self->target, Field<s32>(Field<void*>(self, 0x14), 4), 0x31);
        SendActorMessage(&event);
    }
}

void FinishFishingCatchFade(ActionState* self, StateEvent*) {
    if (!gScreenEffects->fade.IsFading()) {
        HideFishingActor(gFishingManager);
        ChangePlayerState(self, 0xEA);
    }
}

void PresentFishingCatch(ActionState* self) {
    gClock->running = false;
    gScreenEffects->fade.Start(lbl_8034A32C, lbl_8034CC98, 0.2f, true, false);
    SetFishingCatchView(gFishingManager);
    CopyVector(&self->facing, &gFishingManager->direction);
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
    if (bag.CanChange(self->status->item, 1)) {
        u32 selection = gFishingManager->index;
        u32 flags = Field<u32>(gSaveGame, 0x299FC);
        selection = flags | (1u << selection);
        Field<u32>(gSaveGame, 0x299FC) = selection;
        bag.Change(self->status->item, 1);
        self->status->item = GetFishingCatchItem(gFishingManager);
        RefreshPlayerHeldItemModel(self);
        SetActorDisplayHeldItem(self->model, self->motion);
    }
    PlayActorMotionSequence(self->model, SelectPlayerActionMotion(self->animation, 0, 0x35, self->status->item, 0, 4, 0));
    ShowFishingCatchMessage(gFishingManager);
}

void FacePlayerTowardFishingPoint(ActionState* self) {
    Vec direction, delta;
    CopyVector(&delta, &gFishingManager->position);
    Vec position;
    CopyVector(&position, &self->position);
    delta.x -= position.x;
    delta.y -= position.y;
    delta.z -= position.z;
    PSVECNormalize(&delta, &direction);
    CopyVector(&self->facing, &direction);
}

void HandleFishingSessionReply(ActionState* self, StateEvent*) {
    MessageState* message = CurrentMessage();
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
    if (!message->active) {
        switch (message->response) {
        case 0:
            if (bag.Empty()) {
                TryOpenDialogueWindow(message, 1, 0x33, 0x137, -1, 0x70, 0, 0);
            } else if (Field<u8>(gRuntimeState, 0x3F3) ||
                       SavedResident(gSaveGame, 0x24)->location == 0x81) {
                TryOpenDialogueWindow(message, 1, 0x33, 0x136, -1, 0x70, 0, 0);
            } else {
                ActivateFishingSession(gFishingSessionAlias);
                ChangePlayerState(self, 0xEC);
            }
            break;
        case 1:
        default:
            gClock->running = true;
            ChangePlayerState(self, 0);
            break;
        }
    }
}

void HandleFishingSessionInput(ActionState*);

void CheckFishingSessionMotionTransition(ActionState* self, StateEvent*) {
    if (IsCurrentMotionFinished(self->model + 0x54) || !RequiresMotionCompletion(self->model + 0x54)) {
        if (IsCurrentMotionFinished(self->model + 0x54) || 0.0f != UpdatePlayerMovement(self, NULL, NULL, NULL, NULL)) {
            ChangePlayerState(self, 0xEE);
        } else {
            HandleFishingSessionInput(self);
        }
    }
}

void HandleFishingSessionInput(ActionState* self) {
    if (self->flags & 0x800) {
        return;
    }
    if (TryEnterPlayerConditionState(self, self->status->carried ? 0x1F : 0x21, 0x1B,
                    self->status->carried ? 0x23 : 0x25, self->status->carried ? 0x1C : 0x1E,
                    self->status->carried ? 0x1C : 0x1E, 0x1B, 0x1B)) {
        return;
    }
    u32 buttons = padCopyStatus[2];
    if (buttons & 0x1000) {
        StopPlayerMovement(self, 1);
        ChangePlayerState(self, 0x27);
        return;
    }
    if ((buttons & 0x200) && self->status->item) {
        TryStowHeldItem(self, 7);
    } else if (buttons & 0x400) {
        if (!self->status->item && !self->status->carried) {
            ChangePlayerState(self, 3);
        } else if (!self->status->carried) {
            TryStowHeldItem(self, 4);
        }
    } else if ((buttons & 0x2000000) && !self->status->item && !self->status->carried) {
        ChangePlayerState(self, 0x2E);
    }
    if (self->room == 1 && Field<u8>(gRuntimeState, 0x3F1) &&
        !gMapWorld->InWestArea(self->room, &self->position)) {
        ChangePlayerState(self, 0xEF);
    }
}

void HandleFishingSessionExitChoice(ActionState* self, StateEvent*) {
    MessageState* message = CurrentMessage();
    if (!message->active) {
        gClock->running = true;
        switch (message->response) {
        case 0:
            EndFishingSession(gFishingSessionAlias);
            ChangePlayerState(self, 0xEC);
            break;
        case 1:
        default:
            ChangePlayerState(self, 0xF0);
            break;
        }
    }
}

void ReturnPlayerToFishingPosition(ActionState* self) {
    Vec position;
    CopyVector(&position, Field<Vec*>(gFishingSessionAlias, 0x4C));
    SetActorPosition(self->data + 0x30, &position);
    gScreenEffects->fade.Start(lbl_8034A338, lbl_8034CCA0, 1.0f, false, false);
}
}
