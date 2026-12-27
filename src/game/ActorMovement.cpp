#include "game/ActorMovement.h"
#include "game/ActorSpeed.h"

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

void ActorMovement::Step() {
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
        MoveMapObject(collision, &location.vector, &previous, &location.vector);
        location.vector.y = GetMapGroundHeight(gMapWorldAlias, &location.vector);
        if (!SamePositionXZ(proposed.vector, location.vector)) {
            timer = 0;
            moving = 0;
        }
    }
}
