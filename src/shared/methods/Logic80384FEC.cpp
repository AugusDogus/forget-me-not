#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/Scene.h"
#include "game/ScreenEffect.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
void GetRoomPieceFlag(FacilityFlagStorage*, PackedArray*, u32);

static inline void SetFacilitySpeed(MiniObjectFacility* self, f32 speed) {
    FacilityActor*& object = Field<FacilityActor*>(self, 0xFC);
    if (object != NULL) {
        SetRoomObjectAnimationRate(object, speed, 1);
        FacilityFlagStorage flag;
        GetRoomPieceFlag(&flag, &object->flags, FacilityActor::AdvanceAnimation);
        flag.Commit(1);
    }
}

void StartMiniFacilityAnimation(MiniObjectFacility* self) {
    SetFacilitySpeed(self, 1.0f);
}

void StartMiniDepositAnimation(MiniObjectFacility* self) {
    SetFacilitySpeed(self, 1.0f);
}

void ReverseMiniDepositAnimation(MiniObjectFacility* self) {
    SetFacilitySpeed(self, -1.0f);
}

void ReverseMiniLivestockProductAnimation(MiniObjectFacility* self) {
    SetFacilitySpeed(self, -2.0f);
}

extern SceneController* gSceneController;

s32 RequestMiniLivingScene(MiniObjectFacility* self, StateEvent*) {
    if (gScreenEffects->fade.IsFading()) {
        return 0;
    }

    s32 scene;
    switch (PrepareFacilityDialogue(self, facilityInteractionConfigs[Field<s32>(self, 0xD0)].parameter)) {
    default:
    case 0x97:
        switch (Field<s32>(self, 0x108)) {
        default:
        case 1:
            scene = 0x1F;
            break;
        case 2:
            scene = 0x22;
            break;
        case 3:
            scene = 0x20;
            break;
        }
        break;
    case 0x96:
        if (Field<s32>(self, 0x108) != 2) {
            scene = 0x1F;
        } else {
            scene = 0x20;
        }
        break;
    }
    gSceneController->Request(scene, false);
    return 0;
}

bool PollRoomTelevisionResult(Task*, s32);

s32 UpdateMiniTelevisionSession(MiniObjectFacility* self, StateEvent*) {
    if (!gScreenEffects->fade.IsFading()) {
        Task* task = Field<Task*>(self, 0xD8);
        u8 registered = task->ScheduledTask::owner != NULL;
        if (registered == false) {
            gTasks->Register(task, 0xE001);
        } else if (PollRoomTelevisionResult(task, 0)) {
            GXColor black = {0, 0, 0, 255};
            gScreenEffects->fade.Start(black, 0.25f, true, false);
            ++self->state;
            (self->*miniObjectFacilityTable[self->state].enter)();
        }
    }
    return 0;
}
}
