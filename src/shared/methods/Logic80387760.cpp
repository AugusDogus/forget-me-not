#include "game/Barn.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "game/Virtual.h"
#include "wlp0/states/MiniObjectFacility.h"

#ifdef AWL_HOST
#include "game/ChoiceMenu.h"
#include "game/FacilityStorage.h"
#endif

inline FacilityFlag::~FacilityFlag() {}

extern "C" {
extern void* gDialogTask;
#ifdef AWL_HOST
void SetFacilityAnimationRate(MiniObjectFacility*, f32);
#else
extern void* gSaveGame;
#endif

FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

static inline u8 IsReady(FacilityActor* actor) {
#ifdef AWL_HOST
    return actor && actor->finished;
#else
    return actor == NULL ? 0 : Field<u8>(actor, 0xA4);
#endif
}

static inline void ResumeFacility(MiniObjectFacility* self, FacilityActor* actor) {
#ifdef AWL_HOST
    SetFacilityAnimationRate(self, lbl_1_rodata_1E80);
#else
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&Field<PackedArray>(FACILITY_ACTOR(self), 0xD8),
                         FacilityActor::AdvanceAnimation) = 1;
    }
#endif
    self->state = facilityInteractionConfigs[FACILITY_KIND(self)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

s32 FinishMiniLivestockProductPickup(MiniObjectFacility* self, StateEvent*) {
    if (!IsReady(FACILITY_ACTOR(self))) {
        return 0;
    }

    ReleaseDisplayObject(&FACILITY_DISPLAY(self));
    ResumeFacility(self, FACILITY_ACTOR(self));
    return 0;
}

s32 FinishMiniItemBoxInspection(MiniObjectFacility* self, StateEvent*) {
    SendFacilityInteractionComplete(self, 1);
#ifdef AWL_HOST
    delete self->menu;
    self->menu = NULL;
#else
    delete Field<Polymorphic<0>*>(self, 0xD8);
    Field<Polymorphic<0>*>(self, 0xD8) = NULL;
#endif
    ResumeFacility(self, FACILITY_ACTOR(self));
    return 0;
}

s32 FinishMiniDepositAnimation(MiniObjectFacility* self, StateEvent*) {
    FacilityActor* actor = FACILITY_ACTOR(self);
    if (actor == NULL || IsReady(actor)) {
        ResumeFacility(self, actor);
    }
    return 0;
}

s32 HandleMiniRecordInsertChoice(MiniObjectFacility* self, StateEvent*) {
    if (FacilityDialogueBusy(gDialogTask)) {
        return 0;
    }

    switch (FacilityAnswer(gDialogTask)) {
    case -1:
    case 1:
        SendFacilityEvent(self, 1, 0x1B);
        ResumeFacility(self, FACILITY_ACTOR(self));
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
    FacilityActor*& actor = FACILITY_ACTOR(self);
#ifdef AWL_HOST
    if (__fabs(actor->rotation.y) >= 1.5707964f) {
#else
    if (__fabs(Field<f32>(actor, 0xB8)) >= 1.5707964f) {
#endif
        SendFacilityInteractionComplete(self, 1);
#ifdef AWL_HOST
        actor->spin.y = lbl_1_rodata_1E80;
#else
        Field<f32>(actor, 0xD0) = lbl_1_rodata_1E80;
#endif
        ++self->state;
        (self->*miniObjectFacilityTable[self->state].enter)();
    }
    return 0;
}

s32 FinishMiniFacilityReturnTurn(MiniObjectFacility* self, StateEvent*) {
    FacilityActor*& actor = FACILITY_ACTOR(self);
#ifdef AWL_HOST
    f32 step = actor->spin.y;
    f32 angle = step + actor->rotation.y;
#else
    f32 step = Field<f32>(actor, 0xD0);
    f32 angle = step + Field<f32>(actor, 0xB8);
#endif
    if (step < 0.0f) {
        angle *= -1.0f;
    }
    if (angle >= 0.0f) {
        SendFacilityInteractionComplete(self, 1);
#ifdef AWL_HOST
        actor->spin.y = lbl_1_rodata_1E80;
        actor->rotation = origin;
#else
        Field<f32>(actor, 0xD0) = lbl_1_rodata_1E80;
        Field<Vec>(actor, 0xB4) = origin;
#endif
        ResumeFacility(self, actor);
    }
    return 0;
}

s32 UpdateMiniCoopFeedDisplay(MiniObjectFacility*, StateEvent*) {
    RoomPieces* actors = gRoomObjects;
    for (s32 i = 0x82; i <= 0x85; ++i) {
        FacilityActor* actor = FindRoomObjectById(actors, i);
#ifdef AWL_HOST
        actor->flags[FacilityActor::Visible].Clear();
#else
        GetRoomPieceFlag(&actor->flags, FacilityActor::Visible) = 0;
#endif
    }

    s32 id;
#ifdef AWL_HOST
    switch (FacilityFeedLevel()) {
#else
    switch (Field<FeedStock>(gSaveGame, 0x124A4).Level()) {
#endif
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
#ifdef AWL_HOST
    actor->flags[FacilityActor::Visible].Set();
#else
    GetRoomPieceFlag(&actor->flags, FacilityActor::Visible) = 1;
#endif
    return 0;
}
}
