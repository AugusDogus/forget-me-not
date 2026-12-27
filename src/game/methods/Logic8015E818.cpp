#include "game/ActorTarget.h"
#include "game/Task.h"
#include "game/GameTime.h"
#include "game/MapObject.h"
#include "game/State.h"
#include "game/Random.h"
#include "game/VectorMath.h"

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
    s32 trackedId;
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
    s32 actorId;
    PathModel* model;
    PathCollision collision;
    bool persistent;
    u8 fieldFD[0x188 - 0xFD];
    ActorPath path;
    s32 stateIndex;
    s32 previous;
    u32 affinity;
    u32 counter;
    u32 limit;
    u32 elapsed;
    u32 duration;
    bool field1FC;
    bool field1FD;
    bool busy;
    GameTime timer;

    virtual ~VariantTask();
    virtual s32 Tick(u32);
    virtual s32 BeginUpdate(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual void Describe(void*);
    virtual void OnEvent(void*);

    void Save(VariantRecord* out) const {
        out->path = path;
        out->state = stateIndex;
        out->previous = previous;
        out->affinity = affinity;
        out->counter = counter;
        out->limit = limit;
        out->field7C = field1FD;
        out->elapsed = elapsed;
        out->duration = duration;
        out->timer = timer;
        out->field7D = busy;
        out->field88 = field1FC;
    }
};

extern GameTime* gClock;
extern "C" {
extern VariantCache* gRuntimeState;
extern VariantSave* gSaveGame;
extern void* gIconManager;
extern u8* gEventManager;
extern StateEntry<VariantTask, 5, s32 (VariantTask::*)(s32)> lbl_802C6CE0[];
u8 IsActorControlledByEvent(void*, s32);
f32 GetCharacterModelHeight(s32);
void CreateObjectIconForRoom(void*, s32, s32, const Vec*, s32, f32, f32);
s32 FindNearestActorByGroup(ActorPath*, u8*, f32*, s32);
bool CanCatReachTarget(VariantTask*);
s32 ClassifyCatTargetDistance(VariantTask*, s32, f32);
void SelectCatAffinityMotion(VariantTask*);
void SetPetMotionState(VariantTask*, s32, u32, u32);
}

VariantTask::~VariantTask() {
    u8 index = actorId != 41;
    model->Release();
    collision.Detach();
    if (persistent)
        Save(&gSaveGame->state);
    else
        Save(&gRuntimeState->entries[index]);
    GameTime now = *gClock;
    gRuntimeState->lastUpdate = now;
}

extern "C" {
s32 PrepareCatActorDraw(VariantTask* self) {
    Vec minimum = {-1.0f, 0.0f, -1.0f};
    Vec maximum = {1.0f, 2.0f, 1.0f};
    if (IsActorControlledByEvent(gEventManager + 0x60, self->model->id))
        return 0;
    if (self->model->Prepare(self->path.position, self->path.direction, &minimum, &maximum, 0.0f) ==
        true)
        gTasks->DrawQueue::Register(self, 0x2003);
    return 0;
}

bool CanPetContinueMotionNearPlayer(VariantTask* self) {
    if (self->busy == true)
        return true;
    f32 distance = 25.0f;
    u8 mask = 0x1B;
    s32 actor = FindNearestActorByGroup(&self->path, &mask, &distance, self->actorId);
    if (actor == -1)
        return true;

    self->path.trackedId = actor;
    distance = SquareRoot(distance);
    Vec point = self->path.Position();
    const Vec& actorPosition = gSaveGame->positions[actor];
    Vec target = actorPosition;
    Vec delta;
    PSVECSubtract(&target, &point, &delta);
    Vec previous;
    previous = self->path.Direction();
    self->path.SetDirection(delta);
    if (actor == 0) {
        if (self->affinity < 50 || !CanCatReachTarget(self)) {
            self->path.SetDirection(previous);
            return true;
        }
        switch (ClassifyCatTargetDistance(self, 1, distance)) {
        case 2:
            break;
        case 0:
            SelectCatAffinityMotion(self);
            self->busy = true;
            return false;
        case 1:
            SetPetMotionState(self, 32, 4, 6);
            self->busy = true;
            return false;
        }
    }
    self->path.SetDirection(previous);
    return true;
}

void SetPetMotionState(VariantTask* self, s32 next, u32 minimum, u32 maximum) {
    if (next == 35)
        return;
    self->timer = *gClock;
    self->timer.AddMinutes(minimum + NextRandom() % (maximum - minimum + 1));
    self->previous = self->stateIndex;
    self->stateIndex = next;
    self->busy = false;
    if (self->previous != self->stateIndex)
        (self->*lbl_802C6CE0[self->stateIndex].enter)(19);
}

void ShowPetReaction(VariantTask* self, s32 type, f32 offset) {
    VariantSave* data = gSaveGame;
    f32 height = offset + GetCharacterModelHeight(self->actorId);
    CreateObjectIconForRoom(gIconManager, type, data->rooms[self->actorId], &data->positions[self->actorId], 1,
                height, 1.0f);
    if (type == 3) {
        if (self->affinity)
            --self->affinity;
    } else if (type == 1) {
        if (self->affinity < 100)
            ++self->affinity;
    } else if (type == 0) {
        if (self->affinity < 99)
            self->affinity += 2;
    }
}
}
