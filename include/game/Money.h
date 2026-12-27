#ifndef GAME_MONEY_H
#define GAME_MONEY_H

#include "dolphin/types.h"
#include "game/LimitedValue.h"
#include "game/SaveEntry.h"

struct Money : virtual SaveEntry {
    LimitedValue<s32> amount;

    Money() : amount(99999999) {}

    virtual void Serialize(void*);
    virtual ~Money() {}
};

#endif
