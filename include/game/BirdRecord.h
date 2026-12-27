#ifndef GAME_BIRD_RECORD_H
#define GAME_BIRD_RECORD_H

#include "game/AnimalMovement.h"
#include "game/AnimalRecordBase.h"
#include "game/LimitedValue.h"

struct AnimalStat : LimitedValue<s32> {
    bool Empty() const {
        return value == minimum;
    }

    void Reset() {
        value = minimum;
    }
};

// The controller views use AnimalStat for the three-word counters in the record constructors.
struct BirdData : AnimalRecord {
    AnimalMovement movement;
    s32 parentId;
    s32 grade;
    AnimalStat affection;
    AnimalStat stress;
    AnimalStat health;
    GameTime eggDeadline;
    GameTime incubationTimer;
    AnimalStat count;
    AnimalStat interactionPenalties;
    AnimalStat interactionTolerance;
    u8 fieldCC[0xC];
    AnimalStat stressTimer;
    AnimalStat feed;
    AnimalDate fieldF0;
    AnimalStat illness;
    u8 resting;
    u8 handFed;
    u8 treated;
    u8 field107;
    GameTime longDeadline;
    GameTime shortDeadline;
    GameTime lastInteraction;
    GameTime nextAction;
    u32 eggId;
};

struct CompanionData : AnimalRecord {
    AnimalMovement movement;
    AnimalStat affection;
    AnimalStat health;
    AnimalStat stress;
    AnimalStat cleanliness;
    AnimalStat feed;
    AnimalStat statA8;
    AnimalStat statB4;
    u8 handFed;
    u8 becomingIll;
    u8 treated;
    u8 milked;
    AnimalStat illnessCountdown;
    AnimalStat statD0;
    AnimalStat statDC;
    GameTime timeE8;
    GameTime restDeadline;
    GameTime deadline;
    GameTime lastInteraction;
    GameTime lastAction;
    AnimalStat illness;
    AnimalStat treatments;
    AnimalStat stat128;
    AnimalStat chaseDrive;
    AnimalStat woolScore;
    AnimalStat woolGrade;
    AnimalDate lastShearing;
    u8 woolReady;
    u8 talked;
    u8 petted;
    s32 form;
};

struct BirdController : AnimalController<BirdData> {
    struct Motion {
        Vec position;
        Vec velocity;
        Vec acceleration;
        f32 speed;
        bool stopped;
        s32 frame;
        s32 duration;
    };

    Motion motion;
    s32 previous;
};

struct CompanionController : AnimalController<CompanionData> {
    s32 previous;
    s32 target;
    s32 feedTarget;
    s32 item;
    AnimalAction action;
    s32 dialogueStep;
    u8 field138[4];
    LivestockGuide guide;
    s32 changePoint;
    Vec exitDirection;
    u32 timer;
#ifdef AWL_HOST
    u8 notified;
#endif
};

#endif
