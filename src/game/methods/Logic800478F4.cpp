#include "game/Directions.h"
#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/MapWorld.h"
#ifdef AWL_HOST
#include "game/FishingManager.h"
#include "game/PlayerFields.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif
#include "game/RoomActors.h"
#include "game/Rucksack.h"
#include "game/ScreenEffect.h"
#include "game/State.h"
#include "game/VectorMath.h"
#include "game/TargetEvent.h"

inline TargetEvent::~TargetEvent() {}

#ifdef AWL_HOST
typedef PlayerActor PlayerActionState;
typedef FishingManager ActionPoint;
struct ConversationWindow;
typedef ConversationWindow MessageState;
#define FISHING_PLAYBACK(self) PLAYER_PLAYBACK(self)
#else
#define FISHING_PLAYBACK(self) ((self)->model + 0x54)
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
#endif

extern "C" {
s32 SetActorPosition(void*, void*);
#ifdef AWL_HOST
const MotionStep* SelectPlayerActionMotion(ActionState*, s32, s32, s32, s32, s32, u8);
void PlayActorMotionSequence(ResidentSlot*, const MotionStep*);
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
u8 IsCurrentMotionFinished(const MotionSequence*);
s32 RequiresMotionCompletion(const MotionSequence*);
bool IsDialogueWindowActive();
s32 GetEventMessageAnswer(const ConversationWindow*);
#else
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
void PlayActorMotionSequence(s32, s32);
void SetActorDisplayHeldItem(s32, s32);
u8 IsCurrentMotionFinished(s32);
u8 RequiresMotionCompletion(s32);
extern ActionPoint* gFishingManager;
extern void* gRuntimeState;
extern u8* gSaveGame;
#endif
f32 UpdatePlayerMovement(void*, s32*, s32*, Vec*, Vec*);
void RefreshPlayerHeldItemModel(void*);
void StopPlayerMovement(void*, s32);
s32 ChangePlayerState(void*, s32);
void TryStowHeldItem(void*, s32);
u8 TryEnterPlayerConditionState(void*, s32, s32, s32, s32, s32, s32, s32);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
s32 TryOpenDialogueWindow(MessageState*, s32, s32, s32, s32, s32, s32, s32);
#endif
void HideFishingActor(ActionPoint*);
void SetFishingCatchView(ActionPoint*);
void ShowFishingCatchMessage(ActionPoint*);
s32 GetFishingCatchItem(ActionPoint*);
void ActivateFishingSession(void*);
void EndFishingSession(void*);
extern u32 padCopyStatus[];
#ifdef AWL_HOST
extern FishingSession* gFishingSessionAlias;
#else
extern void* gFishingSessionAlias;
#endif
extern MessageState* gDialogTask;
extern GXColor lbl_8034CC98;
extern GXColor lbl_8034CCA0;
extern GXColor lbl_8034A32C;
extern GXColor lbl_8034A338;
}

namespace {
inline MessageState* CurrentMessage() {
    return gDialogTask;
}

#ifndef AWL_HOST
struct PlayerActionState {
    u8 data[0x4C];
    Vec position;
    Vec direction;
    s32 room;
    u8 data68[0xBC - 0x68];
    s32 model;
    u8 animation[0x135C - 0xC0];
    PlayerCommands::Status* status;
    u8 data1360[0x1384 - 0x1360];
    u32 events;
    s32 target;
    s32 kind;
    u8 data1390[0x1454 - 0x1390];
    s32 motion;
};
#endif
} // namespace

extern "C" {
void ResolvePlayerDigResult(PlayerActionState* self, StateEvent*) {
    if (IsCurrentMotionFinished(FISHING_PLAYBACK(self))) {
#ifdef AWL_HOST
        if (gSaveGame->report.value) {
#else
        if (Field<s32>(gSaveGame, 0x14D28)) {
#endif
            ChangePlayerState(self, 0xDC);
        } else {
            ChangePlayerState(self, 0xDF);
        }
#ifdef AWL_HOST
        TargetEvent event(self->target, self->id, 0x31);
#else
        TargetEvent event(self->target, Field<s32>(Field<void*>(self, 0x14), 4), 0x31);
#endif
        SendActorMessage(&event);
    }
}

void FinishFishingCatchFade(PlayerActionState* self, StateEvent*) {
    if (!gScreenEffects->fade.IsFading()) {
        HideFishingActor(gFishingManager);
        ChangePlayerState(self, 0xEA);
    }
}

void PresentFishingCatch(PlayerActionState* self) {
    gClock->running = false;
    gScreenEffects->fade.Start(lbl_8034A32C, lbl_8034CC98, 0.2f, true, false);
    SetFishingCatchView(gFishingManager);
    CopyVector(&self->direction, &gFishingManager->direction);
#ifdef AWL_HOST
    Rucksack& bag = gSaveGame->rucksack;
#else
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
#endif
    if (bag.CanChange(self->status->item, 1)) {
#ifdef AWL_HOST
        gSaveGame->flags |= 1u << gFishingManager->cast.fishIndex;
#else
        u32 selection = gFishingManager->index;
        u32 flags = Field<u32>(gSaveGame, 0x299FC);
        selection = flags | (1u << selection);
        Field<u32>(gSaveGame, 0x299FC) = selection;
#endif
        bag.Change(self->status->item, 1);
        self->status->item = GetFishingCatchItem(gFishingManager);
        RefreshPlayerHeldItemModel(self);
#ifdef AWL_HOST
        SetActorDisplayHeldItem(self->display, self->primary);
#else
        SetActorDisplayHeldItem(self->model, self->motion);
#endif
    }
#ifdef AWL_HOST
    PlayActorMotionSequence(self->display,
                            SelectPlayerActionMotion(&self->animation, 0, 0x35, self->status->item, 0, 4, 0));
#else
    PlayActorMotionSequence(self->model, SelectPlayerActionMotion(self->animation, 0, 0x35, self->status->item, 0, 4, 0));
#endif
    ShowFishingCatchMessage(gFishingManager);
}

void FacePlayerTowardFishingPoint(PlayerActionState* self) {
    Vec direction, delta;
#ifdef AWL_HOST
    CopyVector(&delta, &gFishingManager->cast.position);
#else
    CopyVector(&delta, &gFishingManager->position);
#endif
    Vec position;
    CopyVector(&position, &self->position);
    delta.x -= position.x;
    delta.y -= position.y;
    delta.z -= position.z;
    PSVECNormalize(&delta, &direction);
    CopyVector(&self->direction, &direction);
}

void HandleFishingSessionReply(PlayerActionState* self, StateEvent*) {
    MessageState* message = CurrentMessage();
#ifdef AWL_HOST
    Rucksack& bag = gSaveGame->rucksack;
    if (!IsDialogueWindowActive()) {
        switch (GetEventMessageAnswer(message)) {
#else
    Rucksack& bag = Field<Rucksack>(gSaveGame, 0x50);
    if (!message->active) {
        switch (message->response) {
#endif
        case 0:
            if (bag.Empty()) {
                TryOpenDialogueWindow(message, 1, 0x33, 0x137, -1, 0x70, 0, 0);
#ifdef AWL_HOST
            } else if (gRuntimeState->field3F3 ||
#else
            } else if (Field<u8>(gRuntimeState, 0x3F3) ||
#endif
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

void HandleFishingSessionInput(PlayerActionState*);

void CheckFishingSessionMotionTransition(PlayerActionState* self, StateEvent*) {
    if (IsCurrentMotionFinished(FISHING_PLAYBACK(self)) || !RequiresMotionCompletion(FISHING_PLAYBACK(self))) {
        if (IsCurrentMotionFinished(FISHING_PLAYBACK(self)) || 0.0f != UpdatePlayerMovement(self, NULL, NULL, NULL, NULL)) {
            ChangePlayerState(self, 0xEE);
        } else {
            HandleFishingSessionInput(self);
        }
    }
}

void HandleFishingSessionInput(PlayerActionState* self) {
    if (self->events & 0x800) {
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
#ifdef AWL_HOST
    if (self->room == 1 && AwlFishingActive() &&
#else
    if (self->room == 1 && Field<u8>(gRuntimeState, 0x3F1) &&
#endif
        !gMapWorld->InWestArea(self->room, &self->position)) {
        ChangePlayerState(self, 0xEF);
    }
}

void HandleFishingSessionExitChoice(PlayerActionState* self, StateEvent*) {
    MessageState* message = CurrentMessage();
#ifdef AWL_HOST
    if (!IsDialogueWindowActive()) {
        gClock->running = true;
        switch (GetEventMessageAnswer(message)) {
#else
    if (!message->active) {
        gClock->running = true;
        switch (message->response) {
#endif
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

void ReturnPlayerToFishingPosition(PlayerActionState* self) {
    Vec position;
#ifdef AWL_HOST
    CopyVector(&position, &gFishingSessionAlias->current->position);
    SetActorPosition(static_cast<ItemGroup59*>(self), &position);
#else
    CopyVector(&position, Field<Vec*>(gFishingSessionAlias, 0x4C));
    SetActorPosition(self->data + 0x30, &position);
#endif
    gScreenEffects->fade.Start(lbl_8034A338, lbl_8034CCA0, 1.0f, false, false);
}
}
