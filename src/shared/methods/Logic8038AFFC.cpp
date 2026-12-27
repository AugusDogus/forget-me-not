#include "game/Barn.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

struct FacilitySave {
    u8 fields[0x123D0];
    Barn barn;
};

extern "C" {
extern FacilitySave* gSaveGame;

FacilityFlag GetRoomPieceFlag(PackedArray*, u32);

static inline void ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation) = true;
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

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
    GetRoomPieceFlag(&object->flags, FacilityActor::Visible) = model < 4;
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
    s32 actor = Field<FacilityActor*>(self, 0xFC)->id;
    s32 kind = Field<s32>(self, 0xD0);
    u32 slot = StallIndex(kind, actor);
    u32 index;
    switch (Field<s32>(self, 0xD0)) {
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
    barn = &gSaveGame->barn;
    // A double stall can use the neighboring feed object if this side is occupied.
    if (barn->Feed(slot, index) != 0) {
        switch (Field<s32>(self, 0xD0)) {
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
    barn->SetFeed(slot, index, Field<s32>(self, 0x108));

    // Resolve the model ID for the feed in the selected object.
    switch (Field<s32>(self, 0x108)) {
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
