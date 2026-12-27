#include "game/Field.h"
#include "game/states/ObjectSyosakuState.h"
#include "game/Directions.h"

extern "C" {
s32 GetPlayerExpression(void*);
void SetActorDisplayExpression(s32, s32);
void DisableFishingManager(void*);
u8 IsCurrentMotionFinished(const void*);
s32 RequiresMotionCompletion(const void*);
extern void* gFishingManager;
extern void* gRuntimeState;
extern void* gSaveGame;
extern void* gSceneController;

// The placement callback forwards the word left by the final status update.
// Writing the flag returns the context address. Skipping it returns the display status.
static inline s32 SetPlayerFlag(u8 value) {
    void* context = gRuntimeState;
    Field<u8>(context, 0x3F0) = value;
    return static_cast<s32>(reinterpret_cast<long>(context));
}

s32 ChangePlayerState(ObjectSyosakuState* self, s32 state) {
    if (Field<u8>(gSaveGame, 0x14D35)) {
        switch (state) {
        case 0:
            state = 0xD9;
            break;
        case 1:
            state = 0xDA;
            break;
        }
    }

    void* context = gRuntimeState;
    if (Field<u8>(context, 0x3F1)) {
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
        Field<u8>(context, 0x3F2) = 1;
        Field<u8>(self, 0x14E0) = 0;
    }
    if (Field<s32>(gSceneController, 0x68) == 1 && (state >= 0xEB || state < 0xE2) &&
        Field<u8>(gFishingManager, 0x90)) {
        DisableFishingManager(gFishingManager);
    }

    self->state = state;
    SetActorDisplayExpression(Field<s32>(self, 0xBC), GetPlayerExpression(Field<void*>(self, 0x135C)));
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
        if (!IsCurrentMotionFinished(Field<u8*>(self, 0xBC) + 0x54)) {
            result = RequiresMotionCompletion(Field<u8*>(self, 0xBC) + 0x54);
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
extern void* gFieldView;

void AdjustItemPlacementForCamera(void*, s32 room, Vec* point, const Vec* direction) {
    Mtx rotation;
    Vec step = unitZ;
    PSMTXRotRad(rotation, 'y', Field<f32>(gFieldView, 0x1C) + Field<f32>(gFieldView, 0x90));
    PSMTXMultVec(rotation, &step, &step);
    PSVECScale(&step, &step, 0.1f);
    if (IsPutDownPositionClear(room, &step, direction)) {
        PSVECAdd(point, &step, point);
    }
}
}
