#include "game/ActorTarget.h"
#include "game/Task.h"
#include "game/GameTime.h"
#include "game/MapObject.h"
#include "game/State.h"
#include "game/Random.h"
#include "game/VectorMath.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FrameEvents.h"
#include "game/ResidentSlot.h"
#include "game/SaveGame.h"
#include "game/states/VariantMotionStates.h"
typedef PetPose ActorPath;
typedef SaveGame VariantSave;
// Retain the original destructor symbol used by the secondary vtable entries.
struct VariantTask : VariantMotionStates {
    virtual ~VariantTask();
};
#else
struct EventTarget {
    virtual ~EventTarget() {}

    virtual void Describe(void*);
};

struct ActorId : EventTarget, ActorIdentity {
    ActorId() { group = type = id = -1; }

    virtual ~ActorId() {}

    virtual void OnEvent(void*);
};

template <s32 N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorId {
    s32 SetLocation(s32 room, Vec* position);
};

struct PositionedActor : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorTransform transform;

    PositionedActor(s32 id, s32 type, s32 group);
    virtual ~PositionedActor();
};

struct ActorPath;
extern "C" s32 CalculateActorPathHeading(ActorPath*, Vec);

struct ActorPath {
    s32 room;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec targetDirection;
    f32 speed;
    bool arrived;
    bool aligned;
    MapObjectBase* object;
    s32 heading;
    s32 targetHeading;
    s32 tracking;
    s32 field50;
    bool hidden;

    ~ActorPath();

    void SetDirection(Vec value) {
        direction = value;
        heading = CalculateActorPathHeading(this, value);
    }

    Vec Position() const {
        return position;
    }

    Vec Direction() const {
        return direction;
    }
};

struct PathModel {
    virtual void Release() = 0;
    virtual void Update() = 0;
    virtual bool Prepare(Vec, Vec, const Vec*, const Vec*, f32) = 0;

    s32 id;
};

struct PathCollision : MapObjectBase {
    virtual void Attach();
    virtual void Detach();
    virtual s32 Kind();
    virtual Vec* Position();
    virtual Vec* Heading();
    virtual void Matrices(Mtx world, Mtx inv);

    MapObjectPose* pose;
};

struct VariantRecord {
    u8 field00[8];
    ActorPath path;
    s32 state;
    s32 previous;
    u32 affinity;
    u32 counter;
    u32 limit;
    u32 elapsed;
    u32 duration;
    bool field7C;
    bool field7D;
    GameTime timer;
    bool field88;
    u8 field8C[8];
};

struct VariantSave {
    u8 field00[0x14D50];
    VariantRecord state;
    u8 field14DE4[0x29C78 - 0x14DE4];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];
};

struct VariantCache {
    u8 field00[0x40C];
    GameTime lastUpdate;
    VariantRecord entries[2];
};

struct VariantTask : PositionedActor, Task {
    s32 id;
    PathModel* model;
    PathCollision collision;
    bool persistent;
    u8 fieldFD[0x188 - 0xFD];
    ActorPath status;
    s32 state;
    s32 field64;
    u32 field68;
    u32 counter;
    u32 limit;
    u32 elapsed;
    u32 duration;
    bool field1FC;
    bool field1FD;
    bool field1FE;
    GameTime time;

    virtual ~VariantTask();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual void Describe(void*);
    virtual void OnEvent(void*);

    void Save(VariantRecord* out) const {
        out->path = status;
        out->state = state;
        out->previous = field64;
        out->affinity = field68;
        out->counter = counter;
        out->limit = limit;
        out->field7C = field1FD;
        out->elapsed = elapsed;
        out->duration = duration;
        out->timer = time;
        out->field7D = field1FE;
        out->field88 = field1FC;
    }
};

extern GameTime* gClock;
#endif

extern "C" {
#ifndef AWL_HOST
extern VariantCache* gRuntimeState;
extern VariantSave* gSaveGame;
extern u8* gEventManager;
#endif
extern void* gIconManager;
extern StateEntry<VariantTask, 5, s32 (VariantTask::*)(s32)> lbl_802C6CE0[];
u8 IsActorControlledByEvent(void*, s32);
f32 GetCharacterModelHeight(s32);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
s32 FindNearestActorByGroup(ActorPath*, u8*, f32*, s32);
bool CanCatReachTarget(VariantTask*);
#ifdef AWL_HOST
s32 ClassifyCatTargetDistance(VariantTask*, f32, bool);
#else
s32 ClassifyCatTargetDistance(VariantTask*, s32, f32);
#endif
void SelectCatAffinityMotion(VariantTask*);
void SetPetMotionState(VariantTask*, s32, u32, u32);
}

#ifdef AWL_HOST
VariantTask::~VariantTask() {}

extern "C" s32 CalculateActorPathHeading(PetPose*, Vec);
static inline void SetDirection(PetPose& pose, Vec value) {
    pose.direction = value;
    pose.angle = CalculateActorPathHeading(&pose, value);
}
#define SET_DIRECTION(pose, value) SetDirection(pose, value)
#else
#define SET_DIRECTION(pose, value) (pose).SetDirection(value)

VariantTask::~VariantTask() {
    u8 index = id != 41;
    model->Release();
    collision.Detach();
    if (persistent)
        Save(&gSaveGame->state);
    else
        Save(&gRuntimeState->entries[index]);
    GameTime now = *gClock;
    gRuntimeState->lastUpdate = now;
}
#endif

extern "C" {
s32 PrepareCatActorDraw(VariantTask* self) {
    Vec minimum = {-1.0f, 0.0f, -1.0f};
    Vec maximum = {1.0f, 2.0f, 1.0f};
#ifdef AWL_HOST
    if (IsActorControlledByEvent(&gEventManager->script, self->model->id))
        return 0;
    if (self->model->Update(&self->status.position, &self->status.direction, &minimum, &maximum, 0.0f))
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, self->model->id))
        return 0;
    if (self->model->Prepare(self->status.position, self->status.direction, &minimum, &maximum, 0.0f) ==
        true)
#endif
        gTasks->DrawQueue::Register(self, 0x2003);
    return 0;
}

bool CanPetContinueMotionNearPlayer(VariantTask* self) {
    if (self->field1FE == true)
        return true;
    f32 distance = 25.0f;
    u8 mask = 0x1B;
    s32 actor = FindNearestActorByGroup(&self->status, &mask, &distance, self->id);
    if (actor == -1)
        return true;

    self->status.field50 = actor;
    distance = SquareRoot(distance);
    Vec point = self->status.Position();
    const Vec& actorPosition = gSaveGame->positions[actor];
    Vec target = actorPosition;
    Vec delta;
    PSVECSubtract(&target, &point, &delta);
    Vec previous;
    previous = self->status.Direction();
    SET_DIRECTION(self->status, delta);
    if (actor == 0) {
        if (self->field68 < 50 || !CanCatReachTarget(self)) {
            SET_DIRECTION(self->status, previous);
            return true;
        }
#ifdef AWL_HOST
        switch (ClassifyCatTargetDistance(self, distance, true)) {
#else
        switch (ClassifyCatTargetDistance(self, 1, distance)) {
#endif
        case 2:
            break;
        case 0:
            SelectCatAffinityMotion(self);
            self->field1FE = true;
            return false;
        case 1:
            SetPetMotionState(self, 32, 4, 6);
            self->field1FE = true;
            return false;
        }
    }
    SET_DIRECTION(self->status, previous);
    return true;
}

#undef SET_DIRECTION

void SetPetMotionState(VariantTask* self, s32 next, u32 minimum, u32 maximum) {
    if (next == 35)
        return;
    self->time = *gClock;
    self->time.AddMinutes(minimum + NextRandom() % (maximum - minimum + 1));
    self->field64 = self->state;
    self->state = next;
    self->field1FE = false;
    if (self->field64 != self->state)
        (self->*lbl_802C6CE0[self->state].enter)(19);
}

void ShowPetReaction(VariantTask* self, s32 type, f32 offset) {
    VariantSave* data = gSaveGame;
    f32 height = offset + GetCharacterModelHeight(self->id);
    CreateObjectIconForRoom(gIconManager, type, data->rooms[self->id], &data->positions[self->id], 1,
                height, 1.0f);
    if (type == 3) {
        if (self->field68)
            --self->field68;
    } else if (type == 1) {
        if (self->field68 < 100)
            ++self->field68;
    } else if (type == 0) {
        if (self->field68 < 99)
            self->field68 += 2;
    }
}
}
