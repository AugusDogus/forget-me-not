#ifndef GAME_RESIDENT_SLOT_H
#define GAME_RESIDENT_SLOT_H

#include "game/ResidentChildModel.h"
#ifdef AWL_HOST
#include "game/FaceAnimation.h"
#include "game/FrameArchive.h"
#include "game/MotionSequence.h"
#include "game/QueueItem.h"
#include "game/Task.h"

struct ResidentResources;

struct ActorModelDraw : DrawTask {
    virtual s32 Draw(u32);
    ResidentResources* character;
};
#endif

struct ResidentResources {
    Skeleton* skeleton;
    ActorModel* model;
    GplResource* geometry;
    TexturePalette* base;
    TexturePalette* eyes;
    TexturePalette* mouth;
    TexturePalette* extra;
#ifdef AWL_HOST
    FrameArchive* animation;
    u32 field20;
    GplInstance* object;
    ActorModelDraw draw;
#else
    void* animation;
    u8 field20[0x44 - 0x20];
#endif
};

#ifdef AWL_HOST
typedef MotionSequence ResidentPlayback;

struct ResidentFace {
    ResidentFace() : current(), expression(-1), animation(NULL), character(-1), speaking(false) {}

    AnimationPair current;
    s32 expression;
    FrameArchive* animation;
    s32 character;
    IndexTrack eyes, mouth;
    bool speaking;
};
#else
struct ResidentPlayback {
    u8 state[0xCC];
};

struct ResidentFace {
    u8 field00[0xC];
    void* animation;
    u8 field10[0x38 - 0x10];
};

#endif

struct ResidentSlot {
#ifdef AWL_HOST
    ResidentSlot();
    ~ResidentSlot();
#endif
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    s32 id, variant;
    bool active;
    ResidentResources resources;
    ResidentPlayback playback;
#ifndef AWL_HOST
    ResidentChildModelStorage* childStorage;
#endif
    ResidentFace face;
#ifdef AWL_HOST
    bool locked, submit, testOcclusion, alternateDraw;
    QueueItem link;
#else
    u8 field15C[0x17C - 0x15C];
#endif

    void SetChildStorage(ResidentChildModelStorage* storage) {
#ifdef AWL_HOST
        playback.storage = storage;
#else
        childStorage = storage;
#endif
    }
};

struct StoredResidentSlot : ResidentSlot {
    virtual void Release();
    virtual void Advance();
    virtual bool Update(const Vec*, const Vec*, const Vec*, const Vec*, f32);

    AnimationBank* bank;
};

#endif
