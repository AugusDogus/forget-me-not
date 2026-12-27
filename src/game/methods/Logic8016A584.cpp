#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/SaveGame.h"
#endif
#include "game/Field.h"
#include "game/Random.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
typedef MotionPose ActorTravel;
#else
struct ActorTravel {
    s32 room;
    Vec position;
    Vec direction;
    u8 pad1C[0x10];
    Vec target;
    f32 speed;
    bool arrived;
    bool field3D;
    u32 timer;
    s32 heading;
    s32 targetHeading;
    s32 field4C;
    s32 trackedId;

    Vec Position() const {
        return position;
    }
};

enum TravelActorId { LastActor = 64 };

struct TravelData {
    u8 prefix[0x29C78];
    Vec positions[LastActor + 1];
    Vec directions[LastActor + 1];
    s32 maps[LastActor + 1];

    const Vec* Position(TravelActorId id) const {
        return &positions[id];
    }
};

#endif

static inline void CopyVec(Vec& out, const Vec& point) {
    CopyVector(&out, &point);
}

extern "C" {
#ifndef AWL_HOST
extern TravelData* gSaveGame;
#endif
void PlayDogMotionSound(SimpleMotion*);
s32 CalculateActorPathHeading(ActorTravel*, Vec);

static inline void Face(ActorTravel* path, Vec direction) {
    CopyVec(path->direction, direction);
    path->heading = CalculateActorPathHeading(path, direction);
}

extern u32 lbl_80348910;
extern u32 lbl_80348914;
void SetActorPathTargetByHeading(ActorTravel*, s32, s32, f32);

void BeginDogReactionRun(SimpleMotion* self) {
    f32 speed = 2.0f * ActorSpeed(self->id).Get();
    self->SetMode(0);
    self->Play(7, speed);
#ifdef AWL_HOST
    ActorTravel* path = &self->pose;
#else
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
#endif
    s32 distance;
    if (path->room == 1) {
        distance = 5 + NextRandom() % (lbl_80348910 + 1);
    } else {
        distance = 2 + NextRandom() % (lbl_80348914 + 1);
    }
#ifdef AWL_HOST
    const Vec* target = &gSaveGame->positions[path->trackedId];
#else
    const Vec* target = gSaveGame->Position(static_cast<TravelActorId>(path->trackedId));
#endif
    Vec delta = *target;
    Vec current = path->Position();
    PSVECSubtract(&current, &delta, &delta);
    Face(path, delta);
    path->speed = speed / 30.0f;
    SetActorPathTargetByHeading(path, path->room, path->targetHeading, distance);
    path->arrived = false;
}

void BeginDogFacingReaction(SimpleMotion* self) {
#ifdef AWL_HOST
    ActorTravel* path = &self->pose;
#else
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
#endif
    self->pose.arrived = true;
    self->SetMode(3);
    self->Play(16, ActorSpeed(self->id).Get());
#ifdef AWL_HOST
    const Vec* target = &gSaveGame->positions[path->trackedId];
#else
    const Vec* target = gSaveGame->Position(static_cast<TravelActorId>(path->trackedId));
#endif
    Vec delta = *target;
    Vec current = path->Position();
    PSVECSubtract(&delta, &current, &delta);
    Face(path, delta);
#ifdef AWL_HOST
    self->SetHeading(delta);
#else
    CopyVec(Field<Vec>(self, 0x58), delta);
#endif
    PlayDogMotionSound(self);
}
}
