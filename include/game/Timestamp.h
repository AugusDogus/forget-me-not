#ifndef GAME_TIMESTAMP_H
#define GAME_TIMESTAMP_H

#include "game/GameTime.h"

struct Timestamp : GameTime {
    virtual ~Timestamp() {}

    virtual s32 DaysSince(const GameTime* now) const;
};

#endif
