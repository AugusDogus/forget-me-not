#ifndef GAME_FEED_AMOUNT_H
#define GAME_FEED_AMOUNT_H

#include "dolphin/types.h"

struct FeedAmount {
    s32 value;
    s32 maximum;
    s32 minimum;

    FeedAmount(s32 initial, s32 limit, s32 lower = 0) {
        minimum = lower;
        maximum = limit;
        Set(initial);
    }

    void Set(s32 amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    void Subtract(s32 amount) {
        if (amount < 0) {
            if (value <= maximum - amount) {
                value -= amount;
            } else {
                value = maximum;
            }
        } else {
            if (amount <= value - minimum) {
                value -= amount;
            } else {
                value = minimum;
            }
        }
    }
};

#endif
