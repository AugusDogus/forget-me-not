#ifndef GAME_WILDLIFE_ACTOR_H
#define GAME_WILDLIFE_ACTOR_H

#include "game/PositionedMapObject.h"
#include "game/ResidentSlots.h"

namespace Wildlife {
typedef PositionedMapObject Object;
typedef ResidentResources Model;
typedef MotionSequence Animation;
typedef ResidentExpression TextureSequence;
typedef const MotionStep* Clip;

extern "C" {
Clip SelectLizardMotion(void*, s32, s32);
Clip SelectTanukiMotion(void*, s32, s32, u8);
Clip SelectTurtleMotion(void*, s32, s32);
}

struct Motion {
    bool visible, moving, field02;
    s32 response, previousResponse;
    s32 room;
    u8 kind;
    s32 mode;
    u32 state, previousState, phase;
    s32 timer, cooldown, angle;
    Vec heading, location, target, nextHeading;
    s32 nextAngle;
    u8 variant, alternate;
};

// The actor ID is selected at field creation from the five IDs beginning at 0x2C.
enum Species { Species44 = 0x2C, Species45, Species46, Species47, Species48 };

struct Actor : PositionedActor, Task {
    Actor(Species species, s32 id);
    virtual ~Actor();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 Draw(u32);
    virtual s32 LateUpdate(u32);

    void Step();

    bool active;
    Motion motion;
    Species species;
    Object object;
    Model body;
    Animation animation;
    u8 clips[5];
    TextureSequence texture;
    Object* collision;
};

} // namespace Wildlife

#endif
