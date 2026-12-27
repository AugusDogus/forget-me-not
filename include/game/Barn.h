#ifndef GAME_BARN_H
#define GAME_BARN_H

#include "dolphin/mtx.h"
#ifdef AWL_HOST
#include "game/FeedAmount.h"
#include "game/SaveRecord.h"
#endif

#ifdef AWL_HOST
struct Barn : SaveRecord {
#else
struct Barn {
#endif
    struct Stall {
        void Reset();

        s32 animal;
        u8 enabled;
        u8 field05[3];
        s32 mode;
        u8 count;
        u8 field0D[3];
        s32 feed[2];
    };

    void Assign(u32 slot, s32 animal);
    void Remove(s32 animal);
    bool Empty(u32 slot) const;
    s32 Find(s32 animal) const;
    s32 Animal(u32 slot) const;
    bool HasSpace(u32 slot) const;
    s32 Feed(u32 slot, u32 index) const;
    void SetFeed(u32 slot, u32 index, s32 value);
    void ClearFeed(u32 slot, u32 index);
    bool HasFeed(u32 slot) const;
    bool HasAnyFeed() const;
    s32 Mode(u32 slot) const;
    void SetEnabled(u32 slot, u8 value);
    u8 Enabled(u32 slot) const;
    const Vec* Position(u32 slot) const;
    s32 Nearest(const Vec* point) const;
    s32 NearestFed(const Vec* point) const;
    static s32 DoubleFeedId(u32 slot, u32 index);
    static s32 SingleFeedId(u32 slot, u32 index);

#ifdef AWL_HOST
    FeedAmount feed;
    Stall stalls[8];
    s32 maximum;

    Barn() : feed(36000, 36000), stalls(), maximum(36000) {}
#else
    // FeedBarn's SaveRecord vtable and three feed counters precede its stalls.
    u8 field00[sizeof(void*) + 3 * sizeof(s32)];
    Stall stalls[8];
    s32 fieldD0;
#endif
};

struct FeedStock {
    s32 Level() const;

    u8 field00[4];
    s32 amount;
};

#endif
