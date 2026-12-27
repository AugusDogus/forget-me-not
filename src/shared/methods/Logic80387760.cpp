#include "game/Barn.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

extern "C" {
extern void* gDialogTask;
extern void* gSaveGame;

FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

static inline u8 IsReady(FacilityActor* actor) {
    return actor == NULL ? 0 : Field<u8>(actor, 0xA4);
}

static inline void ResumeFacility(MiniObjectFacility* self, FacilityActor* actor) {
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&Field<PackedArray>(Field<FacilityActor*>(self, 0xFC), 0xD8),
                         FacilityActor::AdvanceAnimation) = 1;
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

s32 FinishMiniLivestockProductPickup(MiniObjectFacility* self, StateEvent*) {
    if (!IsReady(Field<FacilityActor*>(self, 0xFC))) {
        return 0;
    }

    ReleaseDisplayObject(&Field<GplInstance*>(self, 0xD8));
    ResumeFacility(self, Field<FacilityActor*>(self, 0xFC));
    return 0;
}

s32 FinishMiniItemBoxInspection(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
    delete Field<Polymorphic<0>*>(self, 0xD8);
    Field<Polymorphic<0>*>(self, 0xD8) = NULL;
    ResumeFacility(self, Field<FacilityActor*>(self, 0xFC));
    return 0;
}

s32 FinishMiniDepositAnimation(MiniObjectFacility* self, StateEvent*) {
    FacilityActor* actor = Field<FacilityActor*>(self, 0xFC);
    if (actor == NULL || IsReady(actor)) {
        ResumeFacility(self, actor);
    }
    return 0;
}

s32 HandleMiniRecordInsertChoice(MiniObjectFacility* self, StateEvent*) {
    if (Field<s32>(gDialogTask, 0x48) != 0) {
        return 0;
    }

    switch (Field<s32>(gDialogTask, 0x1C0)) {
    case -1:
    case 1:
        SendFacilityEvent(self, 1, 0x1B);
        ResumeFacility(self, Field<FacilityActor*>(self, 0xFC));
        break;
    case 0:
        SendFacilityInteractionComplete(self, 1);
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
        break;
    }
    return 0;
}

s32 FinishMiniFacilityQuarterTurn(MiniObjectFacility* self, StateEvent*) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (__fabs(Field<f32>(actor, 0xB8)) >= 1.5707964f) {
        SendFacilityInteractionComplete(self, 1);
        Field<f32>(actor, 0xD0) = lbl_1_rodata_1E80;
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 FinishMiniFacilityReturnTurn(MiniObjectFacility* self, StateEvent*) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    f32 step = Field<f32>(actor, 0xD0);
    f32 angle = step + Field<f32>(actor, 0xB8);
    if (step < 0.0f) {
        angle *= -1.0f;
    }
    if (angle >= 0.0f) {
        SendFacilityInteractionComplete(self, 1);
        Field<f32>(actor, 0xD0) = lbl_1_rodata_1E80;
        Field<Vec>(actor, 0xB4) = origin;
        ResumeFacility(self, actor);
    }
    return 0;
}

s32 UpdateMiniCoopFeedDisplay(MiniObjectFacility*, StateEvent*) {
    RoomPieces* actors = gRoomObjects;
    for (s32 i = 0x82; i <= 0x85; ++i) {
        FacilityActor* actor = FindRoomObjectById(actors, i);
        GetRoomPieceFlag(&actor->flags, FacilityActor::Visible) = 0;
    }

    s32 id;
    switch (Field<FeedStock>(gSaveGame, 0x124A4).Level()) {
    case 0:
        id = 0x83;
        break;
    case 1:
        id = 0x84;
        break;
    case 2:
        id = 0x85;
        break;
    case 3:
    default:
        id = 0x82;
        break;
    }

    FacilityActor* actor = FindRoomObjectById(actors, id);
    GetRoomPieceFlag(&actor->flags, FacilityActor::Visible) = 1;
    return 0;
}
}
