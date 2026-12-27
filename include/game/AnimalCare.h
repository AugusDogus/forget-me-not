#ifndef GAME_ANIMAL_CARE_H
#define GAME_ANIMAL_CARE_H

#include "game/Barn.h"
#include "game/GameTime.h"
#include "game/SaveRecord.h"
#include "game/FeedAmount.h"

#ifdef AWL_HOST
struct FeedBarn : Barn {
#else
struct FeedBarn : SaveRecord {
    FeedAmount feed;
    Barn::Stall stalls[8];
    s32 maximum;
#endif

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
