#include "game/Barn.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

extern "C" {
extern u8* gSaveGame;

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

s32 UpdateMiniStallFeedModel(MiniObjectFacility* self, StateEvent* event) {
    s32 actor = Field<FacilityActor*>(self, 0xFC)->id;
    s32 kind = Field<s32>(self, 0xD0);
    s32 id = FeedObject(kind, actor);
    u16 model;
    switch (event->kind) {
    case 0x1C:
        switch (FindRoomObjectById(gRoomObjects, id)->index) {
        case 0:
            model = 1;
            break;
        case 1:
            model = 2;
            break;
        case 2:
        default:
            model = 0x13;
            break;
        }
        break;
    case 0x1B: {
        Barn& barn = Field<Barn>(gSaveGame, 0x123D0);
        u32 index = Field<s32>(self, 0xD0) == 0x13 ? 1 : 0;
        if (barn.Feed(StallIndex(kind, actor), index) == 0) {
            model = 0x13;
        } else {
            model = 0;
        }
        ResetFacility(self);
        break;
    }
    default:
        return 3;
    }
    FacilityActor* feed = FindRoomObjectById(gRoomObjects, id);
    feed->index = model;
    GetRoomPieceFlag(&feed->flags, FacilityActor::Visible) = model < 4;
    return 0;
}
}
