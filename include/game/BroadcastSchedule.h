#ifndef GAME_BROADCAST_SCHEDULE_H
#define GAME_BROADCAST_SCHEDULE_H

#include "dolphin/types.h"
#include "game/SaveEntry.h"

struct ProgramHistory {
    s16 episode[9];
    bool seen[9];
};

struct BroadcastSchedule : virtual SaveEntry {
    BroadcastSchedule();
    virtual ~BroadcastSchedule();
    virtual void Serialize(void*);

    s16 limits[9];
    s16 choices[3];
    ProgramHistory history;
    struct Program {
        s16 channel;
        s16 segment;
        s16 offset;
        s16 nightIndex;
        s16 program;
        s16 mode;
    } current;

    void Reset();
    void Refresh();
};

#endif
