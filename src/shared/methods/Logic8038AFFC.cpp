#ifdef AWL_HOST
#include "game/FacilityStorage.h"
#endif
#include "game/Barn.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

#ifndef AWL_HOST
struct FacilitySave {
    u8 fields[0x123D0];
    Barn barn;
};
#endif

extern "C" {
#ifndef AWL_HOST
extern FacilitySave* gSaveGame;
#endif

FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

#ifdef AWL_HOST
s32 ResetFacilityState(MiniObjectFacility*);

static inline s32 ResetFacility(MiniObjectFacility* self) {
    return ResetFacilityState(self);
}
#else
static inline void ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = FACILITY_ACTOR(self);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation) = true;
    }
    self->state = facilityInteractionConfigs[FACILITY_KIND(self)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}
#endif

static inline u16 StallIndex(s32 kind, s32 actor) {
    switch (kind) {
    case 0x13:
    case 0x14:
        return actor - 0x46;
    case 0x15:
        return actor - 0x4E;
    default:
        return 0xFFFF;
    }
}

static inline s32 FeedObject(s32 kind, s32 actor) {
    switch (kind) {
    case 0x13:
        return 2 * (actor - 0x46) + 0x2E;
    case 0x14:
        return 2 * (actor - 0x46) + 0x2F;
    case 0x15:
        return actor - 0x10;
    default:
        return -1;
    }
}

static inline void SetFeedModel(s32 id, u16 model) {
    FacilityActor* object = FindRoomObjectById(gRoomObjects, id);
    object->index = model;
#ifdef AWL_HOST
    object->flags[FacilityActor::Visible].value = model < 4;
#else
    GetRoomPieceFlag(&object->flags, FacilityActor::Visible) = model < 4;
#endif
}

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif
s32 PlaceMiniStallFeed(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }

    Barn* barn;
    s32 actor = FACILITY_ACTOR(self)->id;
    s32 kind = FACILITY_KIND(self);
    u32 slot = StallIndex(kind, actor);
    u32 index;
    switch (FACILITY_KIND(self)) {
    case 0x13:
        index = 1;
        break;
    case 0x14:
        index = 0;
        break;
    case 0x15:
        index = 0;
        break;
    default:
        return 3;
    }

    s32 id = FeedObject(kind, actor);
    s32 target = id;
#ifdef AWL_HOST
    barn = GetEventBarn(gSaveGame);
#else
    barn = &gSaveGame->barn;
#endif
    // A double stall can use the neighboring feed object if this side is occupied.
    if (barn->Feed(slot, index) != 0) {
        switch (FACILITY_KIND(self)) {
        case 0x13:
            target = id + 1;
            index = 0;
            break;
        case 0x14:
            target = id - 1;
            index = 1;
            break;
        default:
            return 3;
        }
    }
    barn->SetFeed(slot, index, FACILITY_ITEM(self));

    // Resolve the model ID for the feed in the selected object.
    switch (FACILITY_ITEM(self)) {
    case 0:
    default:
        id = 0x13;
        break;
    case 3:
        id = 0;
        break;
    case 4:
        id = 3;
        break;
    }
    SetFeedModel(target, id);
    ResetFacility(self);
    return 1;
}
#ifdef __MWERKS__
#pragma pop
#endif
}
