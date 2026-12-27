#include "game/Field.h"

extern "C" {
void sndSeqStop(s32);

s32* StopSongSequence(void* self) {
    s32* value;

    sndSeqStop(Field<s32>(self, 0x18));
    Field<s32>(self, 0x18) = -1;
    value = Field<s32*>(self, 0x1C);
    *value = -1;
    return value;
}
}
