#ifndef GAME_CROP_LEDGER_H
#define GAME_CROP_LEDGER_H

#include "game/SaveEntry.h"
#include "game/Task.h"

struct SpeciesMask : BitMask<11> {
    SpeciesMask() {
        Clear();
    }

    PriorityBit operator[](u32 index);
};

struct CropAmount {
    s32 value;
    s32 maximum;
    s32 minimum;

    CropAmount(s32 initial, s32 limit) {
        minimum = 0;
        maximum = limit;
        value = initial;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    void Add(s32 delta) {
        if (delta < 0) {
            if (minimum - delta <= value) {
                value += delta;
            } else {
                value = minimum;
            }
        } else {
            if (delta <= maximum - value) {
                value += delta;
            } else {
                value = maximum;
            }
        }
    }

    operator s32() const {
        return value;
    }

    void Subtract(s32 delta) {
        if (delta < 0) {
            if (value <= maximum - delta) {
                value -= delta;
            } else {
                value = maximum;
            }
        } else {
            if (delta <= value - minimum) {
                value -= delta;
            } else {
                value = minimum;
            }
        }
    }
};

struct CropLedger : Task, virtual SaveEntry {
    CropLedger();
    virtual ~CropLedger();
    virtual void Serialize(void*);
    virtual s32 BeginUpdate(u32 events);

    SpeciesMask species;
    CropAmount first;
    CropAmount second;
    CropAmount third;
    CropAmount fourth;
    s32 timer;
    u8 active;
};

#endif
