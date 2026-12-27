#ifndef GAME_DOG_MOTION_RECORD_H
#define GAME_DOG_MOTION_RECORD_H

#include "game/GameTime.h"
#include "game/MotionPose.h"
#include "game/SaveRecord.h"

struct DogMotionRecord : virtual SaveRecord {
    DogMotionRecord();
    virtual ~DogMotionRecord();
    virtual void Transfer(void*);

    MotionPose pose;
    bool hidden;
    s32 state;
    s32 previous;
    u32 level;
    u32 minutes;
    u32 minuteLimit;
    u32 hours;
    u32 hourLimit;
    bool pending;
    bool flag;
    GameTime time;
    u8 variant;
    u32 delay;
    u32 interval;
    u8 choice;

    void SetSpawn(struct MotionSpawn* spawn);
};

#endif
