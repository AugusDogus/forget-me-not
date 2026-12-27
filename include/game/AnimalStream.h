#ifndef GAME_ANIMAL_STREAM_H
#define GAME_ANIMAL_STREAM_H

#ifdef AWL_HOST
#include "game/SaveDataManager.h"
typedef SaveStream AnimalStream;
#else
#include "game/GameTime.h"
#include "game/ObjectBoxStorage.h"

namespace {
struct AnimalStream : BoxStream {
    virtual void TransferTime(GameTime* time) = 0;

    void TransferStat(s32& value) {
        Transfer(&value, sizeof(value));
    }

    void TransferFlag(u8& flag) {
        Transfer(&flag, sizeof(flag));
    }
};
} // namespace
#endif

#endif
