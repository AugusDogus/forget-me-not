#include "game/Field.h"
#include "game/SoundVoiceLayout.h"

extern "C" {
void sndSeqStop(s32);

s32* StopSongSequence(void* self) {
    s32* value;

    sndSeqStop(Field<s32>(self, SoundVoiceLayout::Id));
    Field<s32>(self, SoundVoiceLayout::Id) = -1;
    value = Field<s32*>(self, SoundVoiceLayout::Output);
    *value = -1;
    return value;
}
}
