#include "game/Field.h"

extern "C" {
void ClearMotionChildAttachment(s32);

void* DetachDroppedActorFromPlayer(void* self) {
    void* value;

    ClearMotionChildAttachment(Field<s32>(self, 0xBC) + 0x54);
    value = Field<void*>(self, 0x135C);
    Field<s32>((void*)value, 0x148) = 0;
    return value;
}
}
