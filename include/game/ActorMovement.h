#ifndef GAME_ACTOR_MOVEMENT_H
#define GAME_ACTOR_MOVEMENT_H

#include "dolphin/mtx.h"

struct ActorCollision;

union ActorPosition {
    Vec vector;
    f32 component[3];
};

struct ActorMovement {
    u8 field00[0xC1];
    u8 moving;
    u8 fieldC2[0xD4 - 0xC2];
    s32 mode;
    u32 state;
    u8 fieldDC[8];
    s32 timer;
    u8 fieldE8[8];
    Vec heading;
    ActorPosition location;
    Vec target;
    u8 field114[0x128 - 0x114];
    s32 id;
    u8 field12C[0x298 - 0x12C];
    ActorCollision* collision;

    void Step();
};

#endif
