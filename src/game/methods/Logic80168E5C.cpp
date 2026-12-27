#include "game/ActorSpeed.h"
#include "game/Field.h"
#include "game/Random.h"
#include "game/MapObject.h"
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
    ActorTravel path;
};

struct TravelData {
    u8 prefix[0x29C78];
    Vec positions[130];
    s32 maps[130];

    const Vec* Position(s32 id) const {
        return &positions[id];
    }
};

static inline void SetVec(Vec& out, Vec point) {
    CopyVector(&out, &point);
}

static inline void CopyVec(Vec& out, const Vec& point) {
    CopyVector(&out, &point);
}

extern "C" {
extern TravelData* gSaveGame;
extern void* gRuntimeState;
void BeginTimedDogMotion(TravelActor*, s32, u32, u32);
ActorTravel* GetDogMotionSpawn(s32);
void SetActorPathDestination(ActorTravel*, s32, Vec);
u8 AdvanceActorPath(ActorTravel*, s32);
void SetActorPathCollider(ActorTravel*, MapObjectBase*);
u8 IsWithinActorPathRadius(ActorTravel*, Vec, Vec, f32);
s32 CalculateActorPathHeading(ActorTravel*, Vec);
s32 SetActorPosition(void*, Vec*);

static inline void Face(ActorTravel* path, Vec direction) {
    CopyVec(path->direction, direction);
    path->angle = CalculateActorPathHeading(path, direction);
}

void BeginDogFoodApproach(SimpleMotion* self) {
    self->active = true;
    self->SetMode(0);
    self->Play(1, ActorSpeed(self->id).Get());
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
    Vec delta = GetDogMotionSpawn(0)->position;
    Vec current = path->Position();
    PSVECSubtract(&delta, &current, &delta);
    path->speed = ActorSpeed(self->id).Get() / 30.0f;
    Face(path, delta);
    SetActorPathDestination(path, path->map, GetDogMotionSpawn(0)->position);
    path->active = false;
    path->timer = 0;
}

void StartDogRunToRestArea(SimpleMotion* self) {
    f32 speed = 2.0f * ActorSpeed(self->id).Get();
    self->active = true;
    self->SetMode(0);
    self->Play(7, speed);
    Vec delta = GetDogMotionSpawn(1)->position;
    Vec current = Field<Vec>(self, 0x100);
    PSVECSubtract(&delta, &current, &delta);
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
    path->speed = speed / 30.0f;
    Face(path, delta);
    SetActorPathDestination(path, path->map, GetDogMotionSpawn(1)->position);
    path->active = false;
}

void StartDogWalkToRestSpot(SimpleMotion* self) {
    self->SetMode(0);
    self->Play(1, ActorSpeed(self->id).Get());
    Vec delta = GetDogMotionSpawn(2)->position;
    Vec current = Field<Vec>(self, 0x100);
    PSVECSubtract(&delta, &current, &delta);
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
    path->speed = ActorSpeed(self->id).Get() / 30.0f;
    Face(path, delta);
    SetActorPathDestination(path, path->map, GetDogMotionSpawn(2)->position);
    path->active = false;
    Field<u32>(self, 0x13C) = 0;
}

void PlaceDogAtRequestedPosition(TravelActor* self) {
    Vec point = Field<Vec>(self, 0x194);
    Field<MapObjectBase>(self->mapObject, 0).Move(&point, &Field<Vec>(self, 0x4C), &point);
    SetActorPosition(&Field<u8>(self, 0x30), &point);
    CopyVec(Field<Vec>(self, 0x58), Field<Vec>(self, 0x1A0));
    self->path.active = true;
    SetVec(self->path.position, point);
    Face(&self->path, Field<Vec>(self, 0x1A0));
    Field<MapObjectBase>(self->mapObject, 0).enabled = 1;
    SetActorPathCollider(&self->path, &Field<MapObjectBase>(self->mapObject, 0));
}

void FaceDogTowardPlayer(TravelActor* self) {
    SetActorPathDestination(&self->path, self->path.map, gSaveGame->positions[0]);
    self->path.field3D = false;
    Face(&self->path, self->path.Target());
    SetVec(Field<Vec>(self, 0x58), self->path.direction);
}

s32 AdvanceDogFoodApproach(TravelActor* self) {
    AdvanceActorPath(&self->path, 0);
    Vec current;
    SetVec(current, self->path.position);
    Vec delta;
    CopyVec(delta, GetDogMotionSpawn(0)->position);
    if (IsWithinActorPathRadius(&self->path, current, delta, 0.8f) == 1) {
        PSVECSubtract(&delta, &current, &delta);
        Face(&self->path, delta);
        CopyVec(Field<Vec>(self, 0x58), delta);
        if (Field<u8>(gRuntimeState, 0x3F5))
            return 0;
        if (Field<u8>(gSaveGame, 0x299AA) != 1)
            return 0;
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
    ActorTravel* path = &Field<ActorTravel>(self, 0xFC);
    s32 distance;
    if (path->map == 1) {
        distance = 2 + NextRandom() % (lbl_803488FC + 1);
    } else {
        distance = 1 + NextRandom() % (lbl_80348900 + 1);
    }
    f32 length = distance;
    const Vec* target = gSaveGame->Position(path->actor);
    Vec delta = *target;
    Vec current = path->Position();
    PSVECSubtract(&current, &delta, &delta);
    Face(path, delta);
    s32 angle = path->angle;
    angle -= 90;
    angle += NextRandom() % (lbl_80348904 + 1);
    SetActorPathHeading(path, angle);
    path->speed = ActorSpeed(self->id).Get() / 30.0f;
    SetActorPathTargetByHeading(path, path->map, path->angle, length);
    path->active = false;
}
}
