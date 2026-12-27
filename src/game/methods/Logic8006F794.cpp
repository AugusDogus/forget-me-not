#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentAction.h"
#include "game/RuntimeState.h"
extern "C" {
void UpdateResidentActionEffects(Resident*, u32, s32);
u32 SetChildCarryTicks(Resident*, u32);

s32 UpdateChildCarry(ResidentAction* self, u32 flags) {
    UpdateResidentActionEffects(self->resident, flags, -1);
    gRuntimeState->field580 = SetChildCarryTicks(self->resident, roomActors->childCarryTicks + 1);
    return 0;
}
}
#else
extern "C" {
extern void* gRuntimeState;
void UpdateResidentActionEffects(Resident*, u32, s32);
s32 GetChildCarryTicks(Resident*);
s32 SetChildCarryTicks(Resident*, s32);

s32 UpdateChildCarry(void* self, u32 flags) {
    UpdateResidentActionEffects(Field<Resident*>(self, 8), flags, -1);
    s32 count = GetChildCarryTicks(Field<Resident*>(self, 8));
    s32 next = SetChildCarryTicks(Field<Resident*>(self, 8), count + 1);
    Field<s32>(gRuntimeState, 0x580) = next;
    return 0;
}
}
#endif
