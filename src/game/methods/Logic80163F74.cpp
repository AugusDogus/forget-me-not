#include "game/DogMotionRecord.h"
#include "game/FrameEvents.h"
#include "game/Location.h"
#include "game/MapWorld.h"
#include "game/MotionActor.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldActor.inl"
#include "game/FieldEvent.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "sdk/pets.h"
extern "C" s32 SetActorLocation(ItemGroup59&, s32, const Vec*);
#include "sdk/save.h"
struct ItemMessage : FieldEvent {};
#endif

struct MotionSpawn {
    s32 room;
    Vec position;
    s32 angle;
    u8 variant;
};

extern "C" {
#ifndef AWL_HOST
extern ActorLocations* gSaveGame;
extern void* gRuntimeState;
#endif
extern const u32 lbl_8034B868;
extern const u32 lbl_8034B86C;
extern u32 lbl_803488D8;
extern u32 lbl_803488DC;
extern u32 lbl_803488E0;
extern u32 lbl_803488E4;
extern u32 lbl_803488E8;
extern u32 lbl_803488EC;
void SetActorPathHeading(MotionPose*, s32);
void SetActorPathTargetByHeading(MotionPose*, s32, s32, f32);
void SetActorPathCollider(MotionPose*, MapObjectBase*);
s32 CalculateActorPathHeading(MotionPose*, Vec);
void ResetActorPath(MotionPose*);
MotionSpawn* GetDogMotionSpawn(s32);
void UnsetGameTime(GameTime*);
}

inline void DogMotionRecord::SetSpawn(MotionSpawn* spawn) {
    pose.room = spawn->room;
    pose.SetPosition(spawn->position);
    SetActorPathHeading(&pose, spawn->angle);
    variant = spawn->variant;
}

DogMotionRecord::DogMotionRecord() {
    ResetActorPath(&pose);
    SetSpawn(GetDogMotionSpawn(2));
    hidden = false;
    state = 37;
    previous = 1;
    level = 10;
    minutes = 0;
    minuteLimit = 100;
    hours = 0;
    u32 minHours = lbl_8034B868;
    hourLimit = minHours + NextRandom() % (lbl_8034B86C - minHours + 1);
    pending = false;
    flag = false;
    delay = NextRandom() % (lbl_803488D8 + 1);
    interval = NextRandom() % (lbl_803488DC + 1);
    u32 first = lbl_803488E0;
    choice = first + NextRandom() % (lbl_803488E4 - first + 1);
    UnsetGameTime(&time);
}

DogMotionRecord::~DogMotionRecord() {}

#include "game/ActorSpeed.h"
#ifdef AWL_HOST
#include "game/PetController.h"
#endif
#include "game/Field.h"

extern "C" void ResetDogMotionForSleep(DogMotionRecord* self) {
    self->delay = NextRandom() % (lbl_803488E8 + 1);
    self->interval = NextRandom() % (lbl_803488EC + 1);
    self->minutes = 0;
    self->minuteLimit = 5;
    if (self->pose.room == 1) {
        self->SetSpawn(GetDogMotionSpawn(2));
        self->state = 2;
        if (self->hours > self->hourLimit) {
            self->hours = self->hourLimit;
            self->pending = false;
        }
#ifdef AWL_HOST
        gRuntimeState->field3F5 = false;
#else
        Field<bool>(gRuntimeState, 0x3F5) = false;
#endif
    }
}

extern "C" void ApplyDogSpawn(DogMotionRecord* self) {
    MotionSpawn* spawn = GetDogMotionSpawn(2);
    self->pose.room = spawn->room;
    Vec position = spawn->position;
    position.y = gMapWorld->RoomHeight(self->pose.room, &position);
    self->pose.SetPosition(position);
    SetActorPathHeading(&self->pose, spawn->angle);
    self->variant = spawn->variant;
    self->state = 2;
}

inline void MotionPose::SetTargetDirection(Vec dir) {
    CopyVector(&targetDirection, &dir);
    targetHeading = CalculateActorPathHeading(this, dir);
}

inline void MotionPose::SetDirection(Vec dir) {
    CopyVector(&direction, &dir);
    heading = CalculateActorPathHeading(this, dir);
}

#ifndef AWL_HOST
inline ActorEventBase::~ActorEventBase() {}

inline ActorReceiver::ActorReceiver() : group(-1), scene(-1), region(-1) {}

inline ActorReceiver::~ActorReceiver() {}
#endif

inline MotionCollider::MotionCollider() : pose(NULL) {}

inline MotionCollider::~MotionCollider() {}

#ifdef AWL_HOST
// The native list links move these members past the console MapObjectPose offsets.
s32 MotionCollider::Kind() { return pose->room; }
Vec* MotionCollider::Position() { return &pose->position; }
Vec* MotionCollider::Heading() { return &pose->direction; }
#endif

static inline DogMotionRecord& SavedDogMotion() {
#ifdef AWL_HOST
    return AwlSavedDogMotion();
#else
    return Field<DogMotionRecord>(gSaveGame, 0x14DE4);
#endif
}

extern "C" void RestoreDogMotion(MotionActor* self) {
    MotionActor& dst = *self;
    const DogMotionRecord& src = SavedDogMotion();
    dst.pose = src.pose;
#ifdef AWL_HOST
    dst.pose.collider = NULL;
#endif
    dst.hidden = src.hidden;
    dst.state = src.state;
    dst.previous = src.previous;
    dst.level = src.level;
    dst.minutes = src.minutes;
    dst.minuteLimit = src.minuteLimit;
    dst.pending = src.pending;
    dst.hours = src.hours;
    dst.hourLimit = src.hourLimit;
    dst.time = src.time;
    dst.flag = src.flag;
    dst.variant = src.variant;
    dst.delay = src.delay;
    dst.interval = src.interval;
    dst.choice = src.choice;
}

extern "C" void SaveDogMotion(MotionActor* self) {
    DogMotionRecord& dst = SavedDogMotion();
    const MotionActor& src = *self;
    dst.pose = src.pose;
#ifdef AWL_HOST
    dst.pose.collider = NULL;
#endif
    dst.hidden = src.hidden;
    dst.state = src.state;
    dst.previous = src.previous;
    dst.level = src.level;
    dst.minutes = src.minutes;
    dst.minuteLimit = src.minuteLimit;
    dst.pending = src.pending;
    dst.hours = src.hours;
    dst.hourLimit = src.hourLimit;
    dst.time = src.time;
    dst.flag = src.flag;
    dst.variant = src.variant;
    dst.delay = src.delay;
    dst.interval = src.interval;
    dst.choice = src.choice;
}

extern "C" {
extern u32 lbl_803488CC;
extern u32 lbl_803488D0;
extern u32 lbl_803488D4;
void SetActorPathTargetHeading(MotionPose*, s32);
void SetPetMotionState(VariantMotion*, s32, s32, s32);
GameTime GetDogLastUpdateTime(void*);
u8 IsGameTimeUnset(GameTime*);

static inline u32 Turn() {
    return NextRandom() % (lbl_803488CC + 1);
}

void BeginCatWander(VariantMotion* self, s32 low, s32 high, f32 scale) {
#ifdef AWL_HOST
    MotionPose& pose = Field<MotionPose>(&self->status, 0);
#else
    MotionPose& pose = Field<MotionPose>(self, 0x188);
#endif
    pose.speed = scale * ActorSpeed(self->id).Get() / 30.0f;
    const Vec& current = pose.Position();
    if (gMapWorld->InFarm(pose.room, &current) == true) {
        s32 angle = Turn();
        s32 length = low + NextRandom() % (high - low + 1);
        SetActorPathHeading(&pose, angle);
        SetActorPathTargetByHeading(&pose, pose.room, angle, length);
    } else {
        Vec position = pose.position;
        Vec target = pose.target;
        if (156.4f > position.x) {
            target.x = 162.3f;
            target.z = 154.1f;
        } else {
            target.x = 193.5f;
            target.z = 157.0f;
        }
        target.y = gMapWorld->RoomHeight(pose.room, &target);
        Vec dir;
        PSVECSubtract(&position, &target, &dir);
        pose.SetTargetDirection(dir);
        SetActorPathTargetHeading(&pose, pose.heading);
    }
    pose.arrived = false;
}

void SelectCatAffinityMotion(VariantMotion* self) {
#ifdef AWL_HOST
    u32 level = self->field68;
#else
    u32 level = Field<u32>(self, 0x1E8);
#endif
    u8 column = level < 65 ? 0 : level < 85 ? 1 : 2;
    s32 clips[3][3] = {{8, 11, 10}, {33, 8, 10}, {33, 33, 10}};
    u32 first = lbl_803488D0;
    u32 row = first + NextRandom() % (lbl_803488D4 - first + 1);
    SetPetMotionState(self, clips[row][column], 4, 6);
}

void AdvanceDogTimers(MotionActor* actor);

bool CanDogReachTarget(MotionActor* self) {
    MotionPose& pose = self->pose;
    s32 room = pose.room;
    Vec position = pose.position;
    s32 index = pose.trackedId;
    s32 otherRoom = gSaveGame->rooms[index];
#ifdef AWL_HOST
    Vec other = gSaveGame->positions[index];
#else
    Vec other = gSaveGame->Position(index);
#endif
    if (room != otherRoom) {
        return false;
    }
    if (room == 1 &&
        (!gMapWorld->InFarm(room, &position) || !gMapWorld->InFarm(otherRoom, &other))) {
        return false;
    }
    if (gMapWorld->CameraRegion(otherRoom, &other) != -1) {
        return false;
    }
    if (InMap2(gMapWorld, 1, &position) == true) {
        if (!InMap2(gMapWorld, 1, &other)) {
            return false;
        }
    } else if (InMap2(gMapWorld, 1, &other) == true) {
        return false;
    }
    return true;
}

s32 ClassifyDogTargetDistance(MotionActor* self, f32 distance, bool near) {
    u8 level = self->level;
    u8 index = level < 70 ? 0 : level < 90 ? 1 : 2;
    f32 limits[3] = {4.0f, 5.0f, 6.0f};
    f32 limit = level < 50 ? 100.0f : limits[index];
    if (limit < distance) {
        return 2;
    }
    if (near && 1.5f >= distance) {
        return 0;
    }
    return 1;
}
}

extern "C" {
#ifndef AWL_HOST
extern void* gSceneController;
extern void* gResidentManager;
extern u8* gEventManager;
#endif
void BeginDogMotion(MotionActor*, s32);
void BeginTimedDogMotion(MotionActor*, s32, s32, s32);
void SelectNextDogMotion(MotionActor*);
bool IsDogWithinActiveHours(MotionActor*);
MotionModel* FindDogModelSlot(void*, s32);
void LoadDogModelSlot(MotionModel*, s32, s32);
void ReleaseResidentModelSlot(MotionModel*);
bool IsActorControlledByEvent(void*, s32);
double cos(double);
}

static inline void SetState(MotionActor* actor, s32 state) {
    actor->state = 43;
    BeginDogMotion(actor, state);
}

static inline void ChangeState(MotionActor* actor, s32 state, s32 first, s32 second) {
    actor->state = 43;
    BeginTimedDogMotion(actor, state, first, second);
}

MotionActor::MotionActor(s32 actorId, s32 sceneId)
#ifdef AWL_HOST
    : MotionActorBase(sceneId, 1, 0), id(actorId), sender(0), move(), jump() {
#else
    : MotionActorBase(sceneId, 1, 0), id(actorId), start(origin), end(origin), step(origin),
      rate(0.2f), active(true), elapsed(0), duration(0) {
#endif
    ResetActorPath(&pose);
    RestoreDogMotion(this);
    AdvanceDogTimers(this);
#ifdef AWL_HOST
    move.room = 1;
#else
    field18C = 0;
    field190 = 1;
    CopyVector(&point, &origin);
    CopyVector(&heading, &origin);
    CopyVector(&offset, &origin);
    CopyVector(&velocity, &origin);
    distance = 0.0f;
#endif
    timer = 0;
    mode = 0;
    animation = 0;
    speed = 1.0f;
    const Vec& location = pose.Position();
    SetActorLocation(*this, pose.room, &location);
    SetHeading(pose.Direction());
    model = FindDogModelSlot(gResidentManager, id);
    LoadDogModelSlot(model, id, -1);
    collider.ConfigureById(id);
    collider.pose = this;
    collider.Attach();
    SetActorPathCollider(&pose, &collider);
#ifdef AWL_HOST
    if (gSaveGame->player.carried == 56) {
        SetState(this, 17);
        AwlSetCarriedPetModel(model->resources.model);
#else
    if (gSaveGame->IsCarrying(56)) {
        SetState(this, 17);
        Field<void*>(gRuntimeState, 0x3EC) = model->handle;
#endif
    } else if (!IsDogWithinActiveHours(this)) {
        pose.collider = NULL;
        SetState(this, 37);
    } else if (variant == 1) {
        pose.collider = NULL;
        ChangeState(this, 2, 1, 3);
        SelectNextDogMotion(this);
    } else {
        collider.enabled = true;
        ChangeState(this, state, 2, 2);
    }
    cosine = cos(3.1415927f);
}

MotionActor::~MotionActor() {
#ifdef AWL_HOST
    model->Release();
#else
    ReleaseResidentModelSlot(model);
#endif
    collider.Detach();
    SaveDogMotion(this);
    const GameTime now(*gClock);
#ifdef AWL_HOST
    GameTime& lastUpdate = gRuntimeState->startTime;
    if (gRuntimeState->field3FC == this) gRuntimeState->field3FC = NULL;
#else
    GameTime& lastUpdate = Field<GameTime>(gRuntimeState, 0x404);
#endif
    lastUpdate = now;
}

s32 MotionActor::LateUpdate(u32) {
    Vec minimum = {-1.0f, 0.0f, -1.0f};
    Vec maximum = {1.0f, 2.0f, 1.0f};
#ifdef AWL_HOST
    if (IsActorControlledByEvent(&gEventManager->script, model->id)) return 0;
    if (model->Update(&pose.position, &pose.direction, &minimum, &maximum, 0.0f)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, model->id)) {
        return 0;
    }
    if (model->Visible(pose.Position(), pose.Direction(), &minimum, &maximum, 0.0f) == true) {
#endif
        gTasks->DrawQueue::Register(this, 0x2003);
    }
    return 0;
}

struct MotionPlacement {
    s32 room;
    Vec position;
    Vec direction;
};

static inline s32 CheckEvent(MotionActor* self, s32 event, s32 id) {
    switch (event) {
    case 42:
        delete self;
        return 0;
    case 41:
        if (id == -1) {
            return 0;
        }
        return 3;
    case 40:
        return 0;
    case 38:
        return 0;
    }
    return 3;
}

static inline void ApplyPlacement(MotionActor& actor, const MotionPlacement* placement, s32 room,
                                  Vec& position, Vec& direction) {
#ifndef AWL_HOST
    ActorLocations* locations = gSaveGame;
#endif
    CopyVector(&position, &placement->position);
    CopyVector(&direction, &placement->direction);
    SetActorLocation(actor, room, &position);
    actor.collider.Move(&position, &position, &position);
    SetActorLocation(actor, room, &position);
    actor.SetHeading(direction);
    s32 slot = actor.model->id;
#ifdef AWL_HOST
    AwlSetPetLocation(slot, room, position, direction);
#else
    locations->SetPosition(slot, room, position);
    locations->SetDirection(actor.model->id, direction);
#endif
}

#ifdef AWL_HOST
s32 MotionActor::Receive(ItemMessage* message) {
    FieldStateEvent data(*message);
    StateEvent* event = &data;
#else
s32 MotionActor::OnEvent(StateEvent* event) {
#endif
    s32 kind = event->kind;
    if (kind == 50) {
        SetState(this, 1);
        return 0;
    }
    s32 result = CheckEvent(this, kind, model->id);
    if (result == 3) {
        if (event->kind == 31) {
            MotionPlacement* placement = Field<MotionPlacement*>(event, 8);
            s32 room = placement->room;
            Vec position;
            Vec direction;
            ApplyPlacement(*this, placement, room, position, direction);
            pose.room = room;
            pose.SetPosition(position);
            pose.SetDirection(direction);
            return 0;
        }
        return (this->*lbl_802C80C0[state].event)(event);
    }
    return result;
}

extern "C" void AdvanceDogTimers(MotionActor* actor) {
#ifdef AWL_HOST
    GameTime previous = gRuntimeState->startTime;
#else
    GameTime previous = GetDogLastUpdateTime(gRuntimeState);
#endif
    GameTime current = *gClock;
    if (IsGameTimeUnset(&previous) == 1) {
        return;
    }
    if (IsGameTimeUnset(&current) == 1) {
        return;
    }
    u32 elapsed = current.ticks - previous.ticks;
    while (elapsed >= 36000) {
        actor->TickHour();
        elapsed -= 36000;
    }
    while (elapsed >= 600) {
        actor->TickMinute();
        elapsed -= 600;
    }
}
