#include "game/Field.h"
#include "game/RoomActors.h"
#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#endif

struct ActionArgs {
    s32 type;
    u8 data[0x14];

    ActionArgs() : type(0) {}
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
#ifdef AWL_HOST
s32 FindResidentRoomPartner(Resident*, bool, s32);

bool TryFinishResidentPartnerDialogue(ResidentPartnerDialogue* self, u32) {
    if (self->state == 3 && FindResidentRoomPartner(self->resident, self->alternateDialog, 0) == -1) {
        ActionArgs args;
        Resident* actor = self->resident;
        ReplaceResidentAction(self->alternateAction ? 15 : 14, actor->mainStorage, actor, &args);
        return true;
    }
    return false;
}
#else
s32 FindResidentRoomPartner(Resident*, s32, s32);

s32 TryFinishResidentPartnerDialogue(void* self) {
    if (Field<s32>(self, 0x14) == 3 &&
        FindResidentRoomPartner(Field<Resident*>(self, 8), Field<u8>(self, 0xD), 0) == -1) {
        ActionArgs args;
        ActionArgs* parameters = &args;
        s32 type = 14;
        u8* resident = Field<u8*>(self, 8);
        void* target = resident + 0x1B8;
        if (Field<u8>(self, 0xC)) {
            type = 15;
        }
        ReplaceResidentAction(type, target, resident, parameters);
        return 1;
    }
    return 0;
}
#endif
}
