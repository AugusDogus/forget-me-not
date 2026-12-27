#include "dolphin/mtx.h"

#ifdef AWL_HOST
#include "game/EventCharacter.h"

extern "C" void StartEventActorPath(Cast::Actor* actor, f32 speed) {
    if (actor->waypointCount && actor->state != 2) {
        actor->speed = speed;
        actor->Enter(2);
    }
}

extern "C" void ClearEventActorPath(Cast::Actor* actor) {
    actor->path.Reset();
    actor->waypointCount = 0;
    if (actor->state == 2) actor->Enter(1);
}
#else
struct EventCharacter {
    enum State { Idle = 1, FollowingPath = 2 };

    u8 field00[0xD8];
    f32 speed;
    u8 fieldDC[0xF4 - 0xDC];
    u8 path[0x164 - 0xF4];
    Vec points[8];
    u8 count;
    u8 field1C5[0x214 - 0x1C5];
    State state;
};

extern "C" {
s32 EnterEventActorState(EventCharacter*, s32);
void ResetWaypointPath(void*);

void StartEventActorPath(EventCharacter* actor, f32 speed) {
    if (actor->count && actor->state != EventCharacter::FollowingPath) {
        actor->speed = speed;
        EnterEventActorState(actor, EventCharacter::FollowingPath);
    }
}

void ClearEventActorPath(EventCharacter* actor) {
    ResetWaypointPath(actor->path);
    actor->count = 0;
    if (actor->state == EventCharacter::FollowingPath) {
        EnterEventActorState(actor, EventCharacter::Idle);
    }
}
}
#endif
