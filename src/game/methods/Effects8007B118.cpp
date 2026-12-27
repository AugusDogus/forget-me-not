#include "game/RoomActors.h"
#include "game/Task.h"

struct ResidentMasks : RoomActors {
    u32 flags[7];
    BitMask<5> mask;
};

extern "C" {
s32 GetResidentSlotForActor(s32);
u32 GetPackedArrayValue(const PackedArray*, u32);

u8 HasResidentRouteReservation(const ResidentMasks* self, s32 actor) {
    return GetPackedArrayValue(&self->mask, GetResidentSlotForActor(actor)) != 0;
}
}
