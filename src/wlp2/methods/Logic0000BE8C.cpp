#include "game/Field.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "dolphin/mtx.h"

extern "C" {
s32 EnterHybridPlantState(void*, s32);
extern void* gRuntimeState;
extern SceneController* gSceneController;

s32 ResumeHybridPlantAfterFade(void* self) {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    void* selection = gRuntimeState;
    switch (gSceneController->lastScene) {
    case 0x23:
        if (Field<s32>(selection, 0xC) == 0) {
            if (Field<u8>(selection, 0x48)) {
                Field<s32>(self, 0x144) = Field<s32>(selection, 0x3C);
                EnterHybridPlantState(self, 0x16);
            } else {
                Field<s32>(self, 0x144) = Field<s32>(selection, 0x3C);
                Field<s32>(self, 0x148) = Field<s32>(selection, 0x40);
                EnterHybridPlantState(self, 0xB);
            }
        } else {
            EnterHybridPlantState(self, 9);
        }
        break;
    case 0x28:
        if (Field<s32>(selection, 0xC) == 0) {
            if (Field<s32>(selection, 0x20) == 0) {
                EnterHybridPlantState(self, 0x14);
                return 0;
            }
        } else if (Field<s32>(selection, 0x20) == 0) {
            EnterHybridPlantState(self, 9);
            return 0;
        }
        EnterHybridPlantState(self, 1);
        break;
    default:
        EnterHybridPlantState(self, 1);
        break;
    }
    return 0;
}
}

struct RoomAction {
    RoomAction(s32 action, s32 type, s32 target)
        : action(action), type(type), field08(0), field0C(0), target(target), field14(-1),
          field18(-1), field1C(0), position(origin), radius(0.0f) {}

    s32 action;
    s32 type;
    s32 field08, field0C;
    s32 target;
    s32 field14, field18, field1C;
    Vec position;
    f32 radius;

    virtual ~RoomAction() {}
};

extern "C" {
s32 SendActorMessage(const RoomAction&);
extern void* gDialogTask;
}

static inline s32 CheckAction() {
    RoomAction action(0x27, 0x1C, 1);
    return SendActorMessage(action);
}

static inline s32 ResumeClock(void* self) {
    if (Field<s32>(gDialogTask, 0x48) == 0) {
        if (CheckAction() == 1) {
            EnterHybridPlantState(self, 1);
            gClock->running = true;
            Field<u8>(gRuntimeState, 0x49) = 0;
        }
    }
    return 0;
}

extern "C" s32 ResumeAfterHybridHeldItemDialogue(void* self) {
    return ResumeClock(self);
}

extern "C" s32 ResumeAfterHybridClosingMessage(void* self) {
    return ResumeClock(self);
}

extern "C" {
extern void* gSaveGame;
}

static inline void CopyVector(Vec& dst, const Vec& src) {
    dst.x = src.x;
    dst.y = src.y;
    dst.z = src.z;
}

static inline void SetRoomPosition(const Vec& position) {
    void* data = gSaveGame;
    Field<s32>(data, 0x2A290) = 13;
    CopyVector(Field<Vec>(data, 0x29C78), position);
}

static inline void SetRoomHeading(const Vec& heading) {
    void* data = gSaveGame;
    Field<f32>(data, 0x29F84) = heading.x;
    Field<f32>(data, 0x29F88) = heading.y;
    Field<f32>(data, 0x29F8C) = heading.z;
}

extern "C" s32 RequestHybridParentSelection() {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    Vec position = {-2.4f, 0.0f, -4.5f};
    SetRoomPosition(position);
    Vec heading = {0.0f, 0.0f, -1.0f};
    SetRoomHeading(heading);
    Field<bool>(gRuntimeState, 0x48) = false;
    gSceneController->Request(0x23, false);
    return 0;
}

extern "C" s32 RequestHybridInspectionSelection() {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }
    Vec position = {-2.4f, 0.0f, -4.5f};
    SetRoomPosition(position);
    Vec heading = {0.0f, 0.0f, -1.0f};
    SetRoomHeading(heading);
    Field<bool>(gRuntimeState, 0x48) = true;
    gSceneController->Request(0x23, false);
    return 0;
}
