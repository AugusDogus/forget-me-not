#ifndef GAME_ANIMAL_CARE_H
#define GAME_ANIMAL_CARE_H

#include "game/Barn.h"
#include "game/GameTime.h"
#include "game/SaveRecord.h"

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

struct FeedBarn : SaveRecord {
    FeedAmount feed;
    Barn::Stall stalls[8];
    s32 maximum;

    FeedBarn();
    virtual ~FeedBarn() {}
    virtual void Transfer(void*);
};

struct CoopFeed : SaveRecord {
    FeedAmount feed;

    CoopFeed() : feed(0, 24000) {}
    virtual ~CoopFeed() {}

    virtual void Transfer(void*);
};

extern "C" void UnsetGameTime(GameTime*);

struct EggIncubator : SaveRecord {
    virtual ~EggIncubator() {}
    GameTime deadline;
    bool active;

    EggIncubator() : active(false) {
        UnsetGameTime(&deadline);
    }

    virtual void Transfer(void*);
};

extern "C" {
void ConsumeCoopFeed(CoopFeed*);
void StartEggIncubation(EggIncubator*);
void ResetEggIncubation(EggIncubator*);
u8 IsEggIncubationDue(const EggIncubator*);
s32 GetEggIncubationMinutesRemaining(const EggIncubator*);
}

#endif
