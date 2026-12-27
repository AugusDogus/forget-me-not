#include "game/Field.h"
#include "game/RoomActors.h"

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
