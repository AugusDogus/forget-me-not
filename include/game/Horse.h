#ifndef GAME_HORSE_H
#define GAME_HORSE_H

#include "game/AnimalMovement.h"
#include "game/AnimalRecordBase.h"
#include "game/Random.h"

template <class Value> struct BoundedStat {
    Value value;
    Value maximum;
    Value minimum;

    // Horse construction leaves the stat at 0x140 untouched.
    BoundedStat() {}

    BoundedStat(Value initial, Value limit, Value lower = 0) {
        minimum = lower;
        maximum = limit;
        Set(initial);
    }

    void Set(Value amount) {
        value = amount;
        if (value < minimum) {
            value = minimum;
        } else if (maximum < value) {
            value = maximum;
        }
    }

    Value Get() const {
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

    template <class T> void Add(T amount) {
        if (amount < 0) {
            if (minimum - amount <= value) {
                value += amount;
                return;
            }
            value = minimum;
            return;
        }
        if (amount <= maximum - value) {
            value += amount;
            return;
        }
        value = maximum;
    }

    template <class T> void Subtract(T amount) {
        if (amount < 0) {
            if (value <= maximum - amount) {
                value -= amount;
            } else {
                value = maximum;
            }
        } else if (amount <= value - minimum) {
            value -= amount;
        } else {
            value = minimum;
        }
    }
};

typedef BoundedStat<s32> HorseStat;

struct Horse : AnimalRecord {
    enum Command { CommandCount = 13, NoCommand = 14 };
    enum { KeepMotion = 27, NoSound = 0xFFFF };

    AnimalMovement movement;
    HorseStat affection;
    HorseStat training;
    HorseStat energy;
    HorseStat health;
    HorseStat stress;
    HorseStat cleanliness;
    HorseStat stamina;
    HorseStat feedCount;
    HorseStat repeatAllowance;
    u8 becomingIll;
    u8 treated;
    HorseStat illnessCountdown;
    HorseStat annoyance;
    HorseStat stressCounter;
    HorseStat restDuration;
    GameTime deadline;
    GameTime timer;
    GameTime shortDeadline;
    GameTime lastInteraction;
    GameTime lastAction;
    HorseStat illness;
    HorseStat stat140;
    bool talked;
    bool petted;

    HorseStat& GetIllness() {
        return illness;
    }

    HorseStat& GetStamina() {
        return stamina;
    }

    HorseStat& GetStress() {
        return stress;
    }

    HorseStat& GetRestDuration() {
        return restDuration;
    }

    HorseStat& GetIllnessCountdown() {
        return illnessCountdown;
    }

    u8 DeadlinePassed(const GameTime& now) const { return now > deadline ? 1 : 0; }
    void SetDeadline(const GameTime& now);
    f32 BaseSpeed() const;
    f32 TopSpeed() const;

    explicit Horse(s32 id);
    virtual bool Sick() const;
    virtual u8 State() const;
    virtual s32 Affection() const;
};

typedef AnimalAction HorseAction;

extern "C" {
void ScheduleHorseDailyTimers(Horse*);
void ApplyHorseHandFeeding(Horse*, s32);
void ApplyHorseBrushing(Horse*, HorseAction*, u8);
void ResolveHorseShownItemReaction(Horse*, HorseAction*, s32);
void ApplyHorseAnnoyancePenalty(Horse*, HorseAction*);
void CopyHorseActionPreset(Horse*, HorseAction*, s32);

extern s32 horseActionExtraMinutesMin;
extern s32 horseActionExtraMinutesMax;
extern s32 lbl_80347124;
extern s32 lbl_80347128;
}

inline s32 DrawHorseRange(const s32& minimum, const s32& maximum) {
    return minimum + NextRandom() % (maximum - minimum + 1);
}

inline void Horse::SetDeadline(const GameTime& now) {
    deadline = now;
    deadline.AddMinutes(DrawHorseRange(horseActionExtraMinutesMin, horseActionExtraMinutesMax) + 10);
}

inline f32 Horse::BaseSpeed() const {
    f32 speed = lbl_80347124 * energy.value / energy.maximum + 2;
    speed *= 2.0f;
    if (speed < 0.1f) {
        speed = 0.0f;
    }
    return speed;
}

inline f32 Horse::TopSpeed() const {
    u32 scale = lbl_80347128 * training.value / training.maximum + 35;
    f32 speed;
    if (energy.Empty()) {
        speed = 0.7f * BaseSpeed();
    } else {
        speed = BaseSpeed();
    }
    speed = speed * scale / 100.0f;
    if (speed < 0.1f) {
        speed = 0.1f;
    }
    return speed;
}

#endif
