#include "game/GameTime.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/Field.h"
#include "game/Task.h"
#include "game/FrameEvents.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#else
struct Class_802A92F8 : ResidentAction {
    virtual ~Class_802A92F8();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
    u8 data0C[0xC];
    GameTime time;
};
#endif

Class_802A92F8::~Class_802A92F8() {}

extern "C" {
#ifdef AWL_HOST
void UpdateResidentActionEffects(Resident*, u32, s32);
bool IsDialogueWindowActive();
s32 FindResidentRoomPartner(Resident*, bool, s32);

bool UpdateResidentPartnerDialogue(ResidentPartnerDialogue* self, u32 flags) {
    UpdateResidentActionEffects(self->resident, flags, -1);
    if (self->state == 1 && !IsDialogueWindowActive()) {
        self->resident->flags[1].value = 0;
        gClock->running = true;
        self->state = 2;
    } else if (self->state == 0 &&
               FindResidentRoomPartner(self->resident, self->alternateDialog, 0) == -1) {
        self->state = 3;
    }
    return false;
}
#else
extern void* gDialogTask;
void UpdateResidentActionEffects(Resident*, u32, s32);
s32 FindResidentRoomPartner(Resident*, s32, s32);

s32 UpdateResidentPartnerDialogue(void* self, u32 flags) {
    UpdateResidentActionEffects(Field<Resident*>(self, 8), flags, -1);
    void* manager = gDialogTask;
    s32 state = Field<s32>(self, 0x14);
    if (state == 1 && Field<s32>(manager, 0x48) == 0) {
        Field<PriorityMask>(Field<Resident*>(self, 8), 0x15C)[1].value = 0;
        gClock->running = true;
        Field<s32>(self, 0x14) = 2;
    } else if (state == 0 &&
               FindResidentRoomPartner(Field<Resident*>(self, 8), Field<u8>(self, 0xD), 0) == -1) {
        Field<s32>(self, 0x14) = 3;
    }
    return 0;
}
#endif
}
