#ifndef GAME_RESIDENT_SLOT_H
#define GAME_RESIDENT_SLOT_H

#include "game/ResidentChildModel.h"

struct ResidentResources {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
    void* animation;
    u8 field20[0x44 - 0x20];
};

struct ResidentPlayback {
    u8 state[0xCC];
};

struct ResidentFace {
    u8 field00[0xC];
    void* animation;
    u8 field10[0x38 - 0x10];
};

struct ResidentSlot {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    s32 id, variant;
    bool active;
    ResidentResources resources;
    ResidentPlayback playback;
    ResidentChildModelStorage* childStorage;
    ResidentFace face;
    u8 field15C[0x17C - 0x15C];
};

struct StoredResidentSlot : ResidentSlot {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    AnimationBank* bank;
};

#endif
