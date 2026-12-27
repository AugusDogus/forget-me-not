#include "game/Directions.h"
#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

inline FacilityFlag::~FacilityFlag() {}

struct FacilityEvent {
    s32 sender;
    s32 kind;
    s32 field08;
    s32 item;
    s32 target;
    s32 field14;
    s32 field18;
    s32 field1C;
    Vec position;
    f32 angle;

    FacilityEvent(s32 sender, s32 kind, s32 target, s32 item)
        : sender(sender), kind(kind), field08(0), item(item), target(target), field14(-1),
          field18(-1), field1C(0), position(origin), angle(0.0f) {}

    virtual ~FacilityEvent() {}
};

extern "C" {
extern u8* gSaveGame;
extern void** gRecordPlayer;

FacilityFlag GetRoomPieceFlag(PackedArray*, u32);
s32 SendActorMessage(FacilityEvent*);
s32 DequeueLivestockProduct(void*);
void EnableRecordPlayback(void**);
void DisableRecordPlayback(void*);
s32 SelectRecordById(void**, s32);

static inline void ResetFacility(MiniObjectFacility* self) {
    FacilityActor*& actor = Field<FacilityActor*>(self, 0xFC);
    if (actor != NULL) {
        SetRoomObjectAnimationRate(actor, lbl_1_rodata_1E80, 1);
        GetRoomPieceFlag(&actor->flags, FacilityActor::AdvanceAnimation) = true;
    }
    self->state = facilityInteractionConfigs[Field<s32>(self, 0xD0)].initialState;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

s32 SendFacilityInteractionComplete(MiniObjectFacility* self, s32 target) {
    FacilityEvent event(Field<s32>(Field<void*>(self, 0x14), 4), 0x1C, target, 0);
    return SendActorMessage(&event);
}

s32 SendFacilityItemReply(MiniObjectFacility* self, s32 target, s32 item) {
    FacilityEvent event(Field<s32>(Field<void*>(self, 0x14), 4), 0x1D, target, item);
    return SendActorMessage(&event);
}

s32 SendFacilityEvent(MiniObjectFacility* self, s32 target, s32 kind) {
    FacilityEvent event(Field<s32>(Field<void*>(self, 0x14), 4), kind, target, 0);
    return SendActorMessage(&event);
}

static inline void** ItemManager() {
    return gRecordPlayer;
}

s32 SelectMiniRecordForPlayback(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    void** manager = ItemManager();
    DisableRecordPlayback(manager);
    s32 previous = SelectRecordById(manager, Field<s32>(self, 0x108));
    EnableRecordPlayback(manager);
    if (previous == 0) {
        ResetFacility(self);
        return 1;
    }
    Field<s32>(self, 0x108) = previous;
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 0;
}

s32 ReturnMiniPreviousRecord(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    SendFacilityItemReply(self, 1, Field<s32>(self, 0x108));
    ResetFacility(self);
    return 1;
}

s32 CollectMiniLivestockProduct(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    SendFacilityItemReply(self, 1, DequeueLivestockProduct(gSaveGame + 0x11960));
    ++self->state;
    (self->*miniObjectFacilityTable[self->state].enter)();
    return 1;
}

s32 ResetMiniFacilityOnCompletion(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 0x1C) {
        return 3;
    }
    ResetFacility(self);
    return 1;
}
}
