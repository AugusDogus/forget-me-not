#include "game/Field.h"
#include "game/RoomActors.h"

struct ActionArgs;

#ifdef AWL_HOST
#include "game/ResidentBehavior.h"

extern "C" {
ResidentAction* ReplaceResidentAction(s32, ResidentAction*, Resident*, const ActionArgs&);

bool TryStartResidentActionOverride(ResidentAction* self, u32 flags, const ActionArgs& args) {
    if (!(flags & 0x800)) return false;
    Resident* actor = self->resident;
    ReplaceResidentAction(16, GetResidentPriorityAction(actor), actor, args);
    return true;
}
}
#else
struct ActionState {
    u8 header[8];
    Resident* actor;
};

static inline void* ActionSlot(Resident* actor) {
    return &Field<u8>(actor, 0x2B8);
}

extern "C" {
void* ReplaceResidentAction(s32, void*, Resident*, const ActionArgs&);

s32 TryStartResidentActionOverride(ActionState* self, u32 flags, const ActionArgs& args) {
    if (flags & 0x800) {
        ReplaceResidentAction(16, ActionSlot(self->actor), self->actor, args);
        return 1;
    }
    return 0;
}
}
#endif
