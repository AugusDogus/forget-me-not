#ifndef GAME_LIVESTOCK_QUEUE_H
#define GAME_LIVESTOCK_QUEUE_H

#include "game/GameTime.h"
#include "game/SaveRecord.h"
#include "dolphin/mtx.h"

struct LivestockQueue : SaveRecord {
    enum { FirstAnimal = 49, Outside = 1, Barn = 7 };
    // Each entrance has four slots. Both lines merge at slots 8 through 10.
    enum Slot { Station = 11, ToOutside, ToBarn };

    s32 returnRooms[8];
    s32 entries[14];
    u8 arrived[8];
    GameTime timer;

    LivestockQueue();
    virtual ~LivestockQueue() {}
    void Reset();
    void Enqueue(s32 id, s32 room);
    void Arrive(s32 id);
    void Update();
    void Leave(s32 target, s32 room, const Vec* points, s16 count);
    virtual void Transfer(void*);
    void Resume();
};

#endif
