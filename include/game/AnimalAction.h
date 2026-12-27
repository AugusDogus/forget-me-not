#ifndef GAME_ANIMAL_ACTION_H
#define GAME_ANIMAL_ACTION_H

#include "dolphin/mtx.h"

struct AnimalType {
    s32 kind;
    s32 variant;
    s32 id;
    s32 sex;
    u8 field10[0x10];

    virtual u8 Sick() const = 0;
    virtual u8 State() const = 0;
};

struct AnimalAction {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};

struct LivestockGuideRequest {
    Vec position;
    Vec direction;
    s32 mode;
};

struct LivestockGuide {
    LivestockGuideRequest request;
    u32 elapsed;
    u32 turns;
};

struct MapObjectBase;

extern "C" {
void SetLivestockGuideRequest(LivestockGuideRequest*, const LivestockGuideRequest*);
void AdvanceLivestockGuide(LivestockGuide*, MapObjectBase*, Vec*, Vec*, const Vec*, const Vec*);
u8 FindLivestockGuideExit(LivestockGuide*, u8, s32*, Vec*, Vec*, const Vec*, const Vec*, const s32*);
void ResetLivestockGuideCounters(LivestockGuide*);
void TurnLivestockGuide(LivestockGuide*, Vec*, const Vec*);
}

#endif
