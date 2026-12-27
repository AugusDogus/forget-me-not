#include "dolphin/types.h"

struct MapDropSlot {
    s32 actorId;
    s32 dropId;
};

extern "C" s32 BindMapDropSlot(void*, MapDropSlot* slot, s32 dropId) {
    slot->dropId = dropId;
    return slot->actorId;
}
