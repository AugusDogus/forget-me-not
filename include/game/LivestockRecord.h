#ifndef GAME_LIVESTOCK_RECORD_H
#define GAME_LIVESTOCK_RECORD_H

#include "game/AnimalMovement.h"
#include "game/AnimalRecordBase.h"

struct LivestockStat {
    s32 value;
    s32 maximum;
    s32 minimum;

    LivestockStat(s32 initial, s32 limit) {
        minimum = 0;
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

    void Reset() {
        value = minimum;
    }

    void Fill() {
        value = maximum;
    }

    s32 Get() const {
        return value;
    }

    bool Empty() const {
        return value == minimum;
    }

    bool Full() const {
        return value == maximum;
    }

    void Increment() {
        if (value < maximum) {
            ++value;
        }
    }

    void Decrement() {
        if (minimum < value) {
            --value;
        }
    }

    void Add(s32 amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
            } else {
                value = minimum;
            }
        } else {
            if (amount <= maximum - value) {
                value += amount;
            } else {
                value = maximum;
            }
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

struct AnimalTimer : AnimalDate {
    AnimalTimer() : days(0) {}

    virtual ~AnimalTimer() {}

    virtual u32 Days(const GameTime*);

    s32 days;
};

// The save slot contains the complete 0x1AC-byte record, including movement and care timers.
struct Livestock : AnimalRecord {
    AnimalMovement movement;
    s32 disposition;
    LivestockStat affection;
    LivestockStat health;
    LivestockStat stress;
    LivestockStat cleanliness;
    LivestockStat feed;
    LivestockStat stamina;
    GameTime nextMilking;
    GameTime lastPet;
    GameTime lastBrush;
    LivestockStat illness;
    LivestockStat treatment;
    LivestockStat stressTimer;
    LivestockStat statF4;
    LivestockStat annoyances;
    LivestockStat treats;
    u8 growthAge;
    u8 maturityAge;
    GameTime pregnancy;
    AnimalTimer calving;
    LivestockStat trait;
    GameTime wakeTime;
    GameTime deadline;
    LivestockStat milk;
    LivestockStat stat158;
    LivestockStat grade;
    u8 fed;
    u8 hungry;
    u8 field172;
    u8 treated;
    u8 specialFeed;
    u8 milked;
    u8 moved;
    u8 naturalPregnancy;
    u8 orderedPregnancy;
    GameTime field17C;
    u8 field184;
    LivestockStat countdown;
    GameTime field194;
    u8 petted;
    u8 brushed;
    u8 field19E;
    u8 notified;
    u8 field1A0;
    s32 field1A4;
    s32 field1A8;

    Livestock(s32 kind, s32 id);
#ifdef AWL_HOST
    s32 Breed() const {
        switch (kind) {
        case 0:
        case 1:
        default:
            return 0;
        case 7:
            return 1;
        case 13:
            return 2;
        case 19:
            return 3;
        }
    }
#endif
    LivestockStat& StressStat() { return stress; }
    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

typedef AnimalAction LivestockAction;

struct CowController : AnimalController<Livestock> {
    s32 previous;
    s32 recipient;
    s32 feedTarget;
    s32 item;
    AnimalAction action;
    s32 result;
    LivestockGuide guide;
    s32 timer;
};

#endif
