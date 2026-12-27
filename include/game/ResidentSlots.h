#ifndef GAME_RESIDENT_SLOTS_H
#define GAME_RESIDENT_SLOTS_H

#include "game/ResidentSlot.h"
#include "game/RingBuffer.h"

struct ResidentExpression {
    ResidentExpression();

    s32 frame;
    const s32* textures;
    IndexTrack animation;
};

struct ResidentExpressions {
    ResidentExpressions();

    s32 frame;
    const AnimationPair* textures;
    s32 character;
    IndexTrack eyes, mouth;
};

struct SmallResidentSlot : ResidentSlot {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    ResidentExpression expression;
    void* storage;
};

struct LargeResidentSlot : ResidentSlot {
    LargeResidentSlot() { id = 41; }

    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    ResidentExpressions expression;
    void* storage;
};

struct ResidentSlots;
extern "C" ResidentSlots* gResidentManager;

struct ResidentSlots : Singleton<ResidentSlots, &gResidentManager>, Task {
    ResidentSlots();
    virtual ~ResidentSlots();
    virtual s32 BeginUpdate(u32 events);

    ResidentSlot residents[39];
    ResidentSlot variants[2];
    SmallResidentSlot animals[27];
    SmallResidentSlot fallback;
    LargeResidentSlot primary;
    LargeResidentSlot* extras[2];
    u8* catStorage;
    u8* extraStorage[2];
    u8* dogStorage;
    RingBuffer pools[2];
    bool allocated;
    PriorityMask selected;
};

#endif
