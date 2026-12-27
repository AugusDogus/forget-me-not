#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/VectorMath.h"

struct ActorTravel {
    s32 map;
    Vec position;
    Vec direction;
    u8 pad1C[0x10];
    Vec target;
    f32 speed;
    bool active;
    bool field3D;
    u32 timer;
    s32 angle;
    s32 nextAngle;
    s32 field4C;
    s32 actor;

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

static inline void CopyVec(Vec& out, const Vec& point) {
    CopyVector(&out, &point);
}

extern "C" {
extern TravelData* gSaveGame;
void PlayDogMotionSound(SimpleMotion*);
s32 CalculateActorPathHeading(ActorTravel*, Vec);

static inline void Face(ActorTravel* path, Vec direction) {
    CopyVec(path->direction, direction);
    path->angle = CalculateActorPathHeading(path, direction);
}

extern u32 lbl_80348910;
extern u32 lbl_80348914;
void SetActorPathTargetByHeading(ActorTravel*, s32, s32, f32);

void BeginDogReactionRun(SimpleMotion* self) {
    f32 speed = 2.0f * ActorSpeed(self->id).Get();
    self->SetMode(0);
    self->Play(7, speed);
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
    s32 distance;
    if (path->map == 1) {
        distance = 5 + NextRandom() % (lbl_80348910 + 1);
    } else {
        distance = 2 + NextRandom() % (lbl_80348914 + 1);
    }
    const Vec* target = gSaveGame->Position(static_cast<TravelActorId>(path->actor));
    Vec delta = *target;
    Vec current = path->Position();
    PSVECSubtract(&current, &delta, &delta);
    Face(path, delta);
    path->speed = speed / 30.0f;
    SetActorPathTargetByHeading(path, path->map, path->nextAngle, distance);
    path->active = false;
}

void BeginDogFacingReaction(SimpleMotion* self) {
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
    self->active = true;
    self->SetMode(3);
    self->Play(16, ActorSpeed(self->id).Get());
    const Vec* target = gSaveGame->Position(static_cast<TravelActorId>(path->actor));
    Vec delta = *target;
    Vec current = path->Position();
    PSVECSubtract(&delta, &current, &delta);
    Face(path, delta);
    CopyVec(Field<Vec>(self, 0x58), delta);
    PlayDogMotionSound(self);
}
}
