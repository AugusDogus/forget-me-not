#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/MotionActor.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#endif
#include "game/Field.h"
#include "game/Random.h"
#include "game/MapObject.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
typedef MotionPose ActorTravel;
typedef MotionActor TravelActor;

struct MotionSpawn {
    s32 room;
    Vec position;
    s32 angle;
    u8 variant;
};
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
    MapObjectBase* collider;
    s32 heading;
    s32 nextAngle;
    s32 field4C;
    s32 trackedId;

    Vec Target() const {
        return target;
    }

    Vec Position() const {
        return position;
    }
};

struct TravelActor {
    u8 pad00[0xC4];
    u8 mapObject[0x38];
    ActorTravel pose;
};

struct TravelData {
    u8 prefix[0x29C78];
    Vec positions[130];
    s32 maps[130];

    const Vec* Position(s32 id) const {
        return &positions[id];
    }
};

#endif

static inline void SetVec(Vec& out, Vec point) {
    CopyVector(&out, &point);
}

static inline void CopyVec(Vec& out, const Vec& point) {
    CopyVector(&out, &point);
}

extern "C" {
#ifdef AWL_HOST
MotionSpawn* GetDogMotionSpawn(s32);
void SetActorPathDestination(ActorTravel*, s32, const Vec&);
s32 SetActorPosition(ItemGroup59*, Vec*);
#else
extern TravelData* gSaveGame;
extern void* gRuntimeState;
ActorTravel* GetDogMotionSpawn(s32);
void SetActorPathDestination(ActorTravel*, s32, Vec);
s32 SetActorPosition(void*, Vec*);
#endif
void BeginTimedDogMotion(TravelActor*, s32, u32, u32);
u8 AdvanceActorPath(ActorTravel*, s32);
void SetActorPathCollider(ActorTravel*, MapObjectBase*);
u8 IsWithinActorPathRadius(ActorTravel*, Vec, Vec, f32);
s32 CalculateActorPathHeading(ActorTravel*, Vec);

static inline void Face(ActorTravel* path, Vec direction) {
    CopyVec(path->direction, direction);
    path->heading = CalculateActorPathHeading(path, direction);
}

#ifdef AWL_HOST
#define DOG_PATH(actor) (&(actor)->pose)
#define DOG_POSITION(actor) ((actor)->pose.position)
#else
#define DOG_PATH(actor) (&Field<ActorTravel>(actor, 0xFC))
#define DOG_POSITION(actor) Field<Vec>(actor, 0x100)
#endif

void BeginDogFoodApproach(SimpleMotion* self) {
    self->pose.arrived = true;
    self->SetMode(0);
    self->Play(1, ActorSpeed(self->id).Get());
    ActorTravel* path = DOG_PATH(self);
    Vec delta = GetDogMotionSpawn(0)->position;
    Vec current = path->Position();
    PSVECSubtract(&delta, &current, &delta);
    path->speed = ActorSpeed(self->id).Get() / 30.0f;
    Face(path, delta);
    SetActorPathDestination(path, path->room, GetDogMotionSpawn(0)->position);
    path->arrived = false;
    path->collider = 0;
}

void StartDogRunToRestArea(SimpleMotion* self) {
    f32 speed = 2.0f * ActorSpeed(self->id).Get();
    self->pose.arrived = true;
    self->SetMode(0);
    self->Play(7, speed);
    Vec delta = GetDogMotionSpawn(1)->position;
    Vec current = DOG_POSITION(self);
    PSVECSubtract(&delta, &current, &delta);
    ActorTravel* path = DOG_PATH(self);
    path->speed = speed / 30.0f;
    Face(path, delta);
    SetActorPathDestination(path, path->room, GetDogMotionSpawn(1)->position);
    path->arrived = false;
}

void StartDogWalkToRestSpot(SimpleMotion* self) {
    self->SetMode(0);
    self->Play(1, ActorSpeed(self->id).Get());
    Vec delta = GetDogMotionSpawn(2)->position;
    Vec current = DOG_POSITION(self);
    PSVECSubtract(&delta, &current, &delta);
    ActorTravel* path = DOG_PATH(self);
    path->speed = ActorSpeed(self->id).Get() / 30.0f;
    Face(path, delta);
    SetActorPathDestination(path, path->room, GetDogMotionSpawn(2)->position);
    path->arrived = false;
#ifdef AWL_HOST
    path->collider = 0;
#else
    Field<u32>(self, 0x13C) = 0;
#endif
}

void PlaceDogAtRequestedPosition(TravelActor* self) {
#ifdef AWL_HOST
    Vec point = self->move.position.vector;
    self->collider.Move(&point, &self->position, &point);
    SetActorPosition(self, &point);
    self->SetHeading(self->move.direction.vector);
    self->pose.arrived = true;
    self->pose.SetPosition(point);
    Face(&self->pose, self->move.direction.vector);
    self->collider.enabled = true;
    SetActorPathCollider(&self->pose, &self->collider);
#else
    Vec point = Field<Vec>(self, 0x194);
    Field<MapObjectBase>(self->mapObject, 0).Move(&point, &Field<Vec>(self, 0x4C), &point);
    SetActorPosition(&Field<u8>(self, 0x30), &point);
    CopyVec(Field<Vec>(self, 0x58), Field<Vec>(self, 0x1A0));
    self->pose.arrived = true;
    SetVec(self->pose.position, point);
    Face(&self->pose, Field<Vec>(self, 0x1A0));
    Field<MapObjectBase>(self->mapObject, 0).enabled = 1;
    SetActorPathCollider(&self->pose, &Field<MapObjectBase>(self->mapObject, 0));
#endif
}

void FaceDogTowardPlayer(TravelActor* self) {
    SetActorPathDestination(&self->pose, self->pose.room, gSaveGame->positions[0]);
#ifdef AWL_HOST
    self->pose.aligned = false;
    Face(&self->pose, self->pose.targetDirection);
    self->SetHeading(self->pose.direction);
#else
    self->pose.field3D = false;
    Face(&self->pose, self->pose.Target());
    SetVec(Field<Vec>(self, 0x58), self->pose.direction);
#endif
}

s32 AdvanceDogFoodApproach(TravelActor* self) {
    AdvanceActorPath(&self->pose, 0);
    Vec current;
    SetVec(current, self->pose.position);
    Vec delta;
    CopyVec(delta, GetDogMotionSpawn(0)->position);
    if (IsWithinActorPathRadius(&self->pose, current, delta, 0.8f) == 1) {
        PSVECSubtract(&delta, &current, &delta);
        Face(&self->pose, delta);
#ifdef AWL_HOST
        self->SetHeading(delta);
        if (gRuntimeState->field3F5 || !gSaveGame->petFoodAvailable)
            return 0;
#else
        CopyVec(Field<Vec>(self, 0x58), delta);
        if (Field<u8>(gRuntimeState, 0x3F5))
            return 0;
        if (Field<u8>(gSaveGame, 0x299AA) != 1)
            return 0;
#endif
        BeginTimedDogMotion(self, 33, 5, 10);
    }
    return 0;
}

extern u32 lbl_803488FC;
extern u32 lbl_80348900;
extern u32 lbl_80348904;
void SetActorPathHeading(ActorTravel*, s32);
void SetActorPathTargetByHeading(ActorTravel*, s32, s32, f32);

void BeginDogRetreat(SimpleMotion* self) {
    self->SetMode(3);
    self->Play(1, ActorSpeed(self->id).Get());
    ActorTravel* path = DOG_PATH(self);
    s32 distance;
    if (path->room == 1) {
        distance = 2 + NextRandom() % (lbl_803488FC + 1);
    } else {
        distance = 1 + NextRandom() % (lbl_80348900 + 1);
    }
    f32 length = distance;
#ifdef AWL_HOST
    const Vec* target = &gSaveGame->positions[path->trackedId];
#else
    const Vec* target = gSaveGame->Position(path->trackedId);
#endif
    Vec delta = *target;
    Vec current = path->Position();
    PSVECSubtract(&current, &delta, &delta);
    Face(path, delta);
    s32 angle = path->heading;
    angle -= 90;
    angle += NextRandom() % (lbl_80348904 + 1);
    SetActorPathHeading(path, angle);
    path->speed = ActorSpeed(self->id).Get() / 30.0f;
    SetActorPathTargetByHeading(path, path->room, path->heading, length);
    path->arrived = false;
}
}
#undef DOG_POSITION
#undef DOG_PATH
