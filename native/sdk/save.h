#pragma once

#include "game/GameTime.h"
#include "game/SaveDataManager.h"

struct DogMotionRecord;
DogMotionRecord& AwlSavedDogMotion();

// The retail payload contains ticks followed by a GameTime vtable word.
// Never copy native addresses into the slot or load a vptr from the card.
inline void AwlTransferGameTime(SaveStream* stream, GameTime& time) {
    u32 words[2] = {time.ticks, 0x802971D4};
    stream->Transfer(words, sizeof(words));
    if (stream->mode == SaveStream::Read) time.ticks = words[0];
}
