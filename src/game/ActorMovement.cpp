#include "game/ActorMovement.h"
#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/WildlifeActor.h"
#endif

extern void* gMapWorldAlias;

extern "C" {
void MoveMapObject(ActorCollision* collision, const Vec* next, const Vec* previous, Vec* result);
f32 GetMapGroundHeight(void* map, const Vec* position);
}

static inline bool SamePositionXZ(const Vec& proposed, const Vec& resolved) {
    if (proposed.x != resolved.x || proposed.z != resolved.z) {
        return false;
    }
    return true;
}

#ifdef AWL_HOST
void Wildlife::Actor::Step() {
    bool& moving = motion.moving;
    s32 mode = motion.mode;
    u32 state = motion.state;
    s32& timer = motion.timer;
    s32 id = species;
    Vec& heading = motion.heading;
    Vec& target = motion.target;
    ActorPosition location;
    location.vector = motion.location;
#else
void ActorMovement::Step() {
#endif
    if (moving == 1) {
        bool fast = mode == 2 && state == 2;
        ActorPosition proposed;
        Vec previous = location.vector;
        f32 step = ActorSpeed(id).Get() / 30.0f;
        f32 distance = PSVECDistance(&target, &location.vector);
        if (fast) {
            step *= 1.5f;
        }
        Vec delta;
        delta.x = heading.x;
        delta.y = heading.y;
        delta.z = heading.z;
        if (distance <= step) {
            moving = 0;
            timer = 0;
        } else {
            PSVECScale(&delta, &delta, step);
            PSVECAdd(&location.vector, &delta, &location.vector);
        }

        proposed = location;
#ifdef AWL_HOST
        collision->Move(&location.vector, &previous, &location.vector);
#else
        MoveMapObject(collision, &location.vector, &previous, &location.vector);
#endif
        location.vector.y = GetMapGroundHeight(gMapWorldAlias, &location.vector);
#ifdef AWL_HOST
        motion.location = location.vector;
#endif
        if (!SamePositionXZ(proposed.vector, location.vector)) {
            timer = 0;
            moving = 0;
        }
    }
}
