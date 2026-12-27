#ifndef GAME_ACTOR_SPEED_H
#define GAME_ACTOR_SPEED_H

#include "dolphin/types.h"

extern f32 actorSpeeds[49];
extern f32 groupSpeeds[28];
extern f32 smallGroupSpeeds[5];

struct ActorSpeed {
    enum Table { Actor, Group, SmallGroup };
    explicit ActorSpeed(s32 id, Table table = Actor) : value(NULL) {
        switch (table) {
        case Actor: Select(id); break;
        case Group: SelectGroup(id); break;
        case SmallGroup: SelectSmallGroup(id); break;
        }
    }
    virtual ~ActorSpeed() {}

    void Select(s32 id);
    void SelectGroup(s32 id);
    void SelectSmallGroup(s32 id);
    f32 Get() const { return *value; }

    f32* value;
};

struct ActorMotion {
    u8 field00[0xBC];
    s32 id;
    void* model;
    u8 fieldC4[0x14];
    bool fieldD8;
    u8 fieldD9[3];
};

// The two controllers share the same model interface but store their animation
// state at different offsets. The first also tracks a variation of the clip.
#ifdef AWL_HOST
struct VariantMotion;
#else
struct VariantMotion : ActorMotion {
    u8 fieldDC[0x174 - 0xDC];
    u32 frames;
    s32 animation;
    s32 animationMode;
    f32 rate;
    s32 variation;
    struct CatStatus {
        s32 room;
        u8 field18C[0x1C4 - 0x18C];
        bool active;
    } status;

    bool& Arrived() { return status.active; }
    bool& CollisionEnabled() { return fieldD8; }
    s32& Room() { return status.room; }

    void Restore();
    void Play(s32 clip, s32 variation, f32 speed, bool force = false);
    void SetMode(s32 mode);
    void Enter(s32 mode, s32 clip, s32 variation);
};
#endif

#ifdef AWL_HOST
struct SimpleMotion;
#else
struct SimpleMotion : ActorMotion {
    u8 fieldDC[0xFC - 0xDC];
    struct DogStatus {
        s32 room;
        u8 field100[0x38];
        bool arrived;
    } pose;
    u8 field13C[0x200 - 0x13C];
    u32 timer;
    s32 animation;
    s32 mode;
    f32 speed;

    bool& CollisionEnabled() { return fieldD8; }
    void Restore();
    void Play(s32 clip, f32 speed, bool force = false);
    void SetMode(s32 mode);
    void Enter(s32 mode, s32 clip);
};
#endif

#endif
