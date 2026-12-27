#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/VectorMath.h"
#include "dolphin/mtx.h"

extern "C" {
extern const s8 lbl_8034A538[4];
extern void* gIconManager;
Vec GetResidentModelPosition(Resident*);
void CreateCurrentRoomObjectIcon(void*, s32, const Vec*, s32, f32, f32);

s32 HandleInteractiveChildPickupEvent(void* self, const void* event) {
    switch (Field<s32>(event, 4)) {
    case 28: {
        Resident* actor = Field<Resident*>(self, 8);
        Vec* point = &Field<Vec>(actor, 0x358);
        const Vec& position = GetResidentModelPosition(actor);
        CopyVector(point, &position);
        CreateCurrentRoomObjectIcon(gIconManager, lbl_8034A538[Field<s32>(self, 0x10)], point, 1, 1.0f, 1.0f);
        Field<u8>(self, 0xC) = 1;
        return 1;
    }
    }
    return 3;
}

extern u8* gSaveGame;
extern void* gRuntimeState;
s32 SetInteractiveChildHoldTicks(Resident*, s32);
s32 SetHeldChildStickUpCount(Resident*, s32);
s32 SetHeldChildYButtonCount(Resident*, s32);
s32 SetHeldChildXButtonCount(Resident*, s32);
void SetDailyChildInteractionCount(void*, u32);
}

struct Class_802A94B8 : ResidentAction {
    virtual ~Class_802A94B8();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A94B8::~Class_802A94B8() {
    void* event = gRuntimeState;
    Field<s32>(event, 0x57C) = -1;
    Field<s32>(event, 0x584) = 0;
    Field<s32>(event, 0x588) = 0;
    SetInteractiveChildHoldTicks(resident, 0);
    SetHeldChildStickUpCount(resident, 0);
    SetHeldChildYButtonCount(resident, 0);
    SetHeldChildXButtonCount(resident, 0);
    u8* stats = gSaveGame + 0x14A68;
    SetDailyChildInteractionCount(stats, Field<u8>(stats, 0x67) + 1);
}

extern "C" {
void SetResidentPosition(Resident*, const Vec&, s32);
void UpdateResidentActionEffects(Resident*, u32, s32);
s32 GetInteractiveChildHoldTicks(Resident*);

s32 UpdateInteractiveChildHold(void* self, u32 flags) {
    UpdateResidentActionEffects(Field<Resident*>(self, 8), flags, -1);
    SetResidentPosition(Field<Resident*>(self, 8), GetResidentModelPosition(Field<Resident*>(self, 8)), 1);
    s32 count = GetInteractiveChildHoldTicks(Field<Resident*>(self, 8));
    s32 next = SetInteractiveChildHoldTicks(Field<Resident*>(self, 8), count + 1);
    Field<s32>(gRuntimeState, 0x57C) = next;
    return 0;
}
}
