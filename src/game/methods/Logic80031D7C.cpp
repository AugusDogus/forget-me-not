#include "game/Field.h"
#include "game/states/ObjectSyosakuState.h"
#include "game/Directions.h"
#ifdef AWL_HOST
#include "game/FieldView.h"
#include "game/PlayerActor.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/world.h"
#endif

extern "C" {
#ifdef AWL_HOST
void SetActorDisplayExpression(ResidentSlot*, s32);
#else
s32 GetPlayerExpression(void*);
void SetActorDisplayExpression(s32, s32);
#endif
void DisableFishingManager(void*);
u8 IsCurrentMotionFinished(const void*);
s32 RequiresMotionCompletion(const void*);
extern void* gFishingManager;
#ifndef AWL_HOST
extern void* gRuntimeState;
extern void* gSaveGame;
extern void* gSceneController;
#endif

// The placement callback forwards the word left by the final status update.
// Writing the flag returns the context address. Skipping it returns the display status.
static inline s32 SetPlayerFlag(u8 value) {
    void* context = gRuntimeState;
#ifdef AWL_HOST
    gRuntimeState->field3F0 = value;
#else
    Field<u8>(context, 0x3F0) = value;
#endif
    return static_cast<s32>(reinterpret_cast<saddr>(context));
}

#ifdef AWL_HOST
s32 ChangePlayerState(PlayerActor* self, s32 state) {
    if (gSaveGame->report.active) {
#else
s32 ChangePlayerState(ObjectSyosakuState* self, s32 state) {
    if (Field<u8>(gSaveGame, 0x14D35)) {
#endif
        switch (state) {
        case 0:
            state = 0xD9;
            break;
        case 1:
            state = 0xDA;
            break;
        }
    }

#ifdef AWL_HOST
    if (gRuntimeState->field3F1) {
#else
    void* context = gRuntimeState;
    if (Field<u8>(context, 0x3F1)) {
#endif
        switch (state) {
        case 0:
            state = 0xED;
            break;
        case 1:
            state = 0xEE;
            break;
        }
    }
    if (state == 0x12) {
#ifdef AWL_HOST
        gRuntimeState->field3F2 = true;
        self->linked.enabled = 0;
    }
    if (gSceneController->currentMode == 1 && (state >= 0xEB || state < 0xE2) &&
        AwlFishingManagerEnabled()) {
#else
        Field<u8>(context, 0x3F2) = 1;
        Field<u8>(self, 0x14E0) = 0;
    }
    if (Field<s32>(gSceneController, 0x68) == 1 && (state >= 0xEB || state < 0xE2) &&
        Field<u8>(gFishingManager, 0x90)) {
#endif
        DisableFishingManager(gFishingManager);
    }

    self->state = state;
#ifdef AWL_HOST
    SetActorDisplayExpression(self->display, GetPlayerExpression(self->status));
#else
    SetActorDisplayExpression(Field<s32>(self, 0xBC), GetPlayerExpression(Field<void*>(self, 0x135C)));
#endif
    (self->*objectSyosakuStateTable[self->state].enter)();

    s32 result;
    switch (self->state) {
    case 1:
    case 2:
    case 0x12:
    case 0x99:
    case 0x9A:
    case 0xB0:
    case 0xDA:
    case 0xE5:
    case 0xEE:
        result = SetPlayerFlag(0);
        break;
    case 0:
    case 0xD9:
    case 0xED:
#ifdef AWL_HOST
        if (!IsCurrentMotionFinished(&self->display->playback)) {
            result = RequiresMotionCompletion(&self->display->playback);
#else
        if (!IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
            result = RequiresMotionCompletion(Field<u8*>(self, 0xBC) + 0x54);
#endif
            if (static_cast<u8>(result)) {
                break;
            }
        }
        result = SetPlayerFlag(0);
        break;
    default:
        result = SetPlayerFlag(1);
        break;
    }
    return result;
}

u8 IsPutDownPositionClear(s32, const Vec*, const Vec*);
#ifndef AWL_HOST
extern void* gFieldView;
#endif

void AdjustItemPlacementForCamera(void*, s32 room, Vec* point, const Vec* direction) {
    Mtx rotation;
    Vec step = unitZ;
#ifdef AWL_HOST
    PSMTXRotRad(rotation, 'y', gFieldView->settings.rotation.y + gFieldView->orbitRotation.y);
#else
    PSMTXRotRad(rotation, 'y', Field<f32>(gFieldView, 0x1C) + Field<f32>(gFieldView, 0x90));
#endif
    PSMTXMultVec(rotation, &step, &step);
    PSVECScale(&step, &step, 0.1f);
    if (IsPutDownPositionClear(room, &step, direction)) {
        PSVECAdd(point, &step, point);
    }
}
}
