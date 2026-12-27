#include "game/ActorTarget.h"
#include "game/RoomGroup.h"
#include "game/Task.h"
#include "game/GameTime.h"
#include "game/MapWorld.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/FrameEvents.h"
#include "game/PetController.h"
#include "game/ResidentSlot.h"
#include "game/SaveGame.h"
#include "game/Scene.h"
#include "sdk/pets.h"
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

#endif

enum ActorIndex { InvalidActor = -1, LastActor = 64 };

struct ActorPath;
extern "C" s32 CalculateActorPathHeading(ActorPath*, Vec);

struct ActorPath {
    RoomId room;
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
    ActorIndex trackedId;
    bool hidden;

    ~ActorPath();

    void SetDirection(Vec value) {
        direction = value;
        heading = CalculateActorPathHeading(this, value);
    }

    void SetTargetDirection(Vec value) {
        targetDirection = value;
        targetHeading = CalculateActorPathHeading(this, value);
    }

    void SetPosition(Vec value) {
        position = value;
    }

    Vec Direction() const {
        return direction;
    }
};

#ifdef AWL_HOST
typedef VariantMotion VariantTask;
extern "C" void ResetPetMotionForHiding(VariantTask*);
extern "C" s32 SetActorLocation(ItemGroup59*, s32, Vec*);
#else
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

struct VariantSave {
    u8 field00[0x29C78];
    Vec positions[65];
    Vec directions[65];
    s32 rooms[65];

    s32 Room(ActorIndex id) const {
        return rooms[id];
    }

    const Vec& Position(ActorIndex id) const {
        return positions[id];
    }

    void SetLocation(ActorIndex id, s32 room, Vec point) {
        rooms[id] = room;
        positions[id] = point;
    }

    void SetDirection(ActorIndex id, Vec value) {
        directions[id] = value;
    }
};

struct VariantTask;
extern "C" void ResetPetMotionForHiding(VariantTask*);

struct VariantTask : PositionedActor, Task {
    ActorIndex actorId;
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
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual void Describe(void*);
    virtual void OnEvent(void*);

    void Hide() {
        if (!path.hidden)
            ResetPetMotionForHiding(this);
        path.hidden = true;
    }

    void SyncLocation(Vec point) {
        ActorLink<2>::SetLocation(path.room, &point);
    }

    void Restore();
};

struct SceneStatus {
    u8 field00[0x5C];
    s32 mode;
    u8 field60[8];
    RoomId room;
};

#endif

extern "C" {
#ifndef AWL_HOST
extern VariantSave* gSaveGame;
extern u8* gEventManager;
extern SceneStatus* gSceneController;
#endif
extern StateEntry<VariantTask, 5, s32 (VariantTask::*)(s32), s32 (VariantTask::*)(u32)>
    lbl_802C6CE0[];
u8 IsActorControlledByEvent(void*, s32);
bool CanHideCat(const VariantTask*);

#ifdef AWL_HOST
s32 BeginCatActorUpdate(VariantTask* self, u32 events) {
    s32 result = 0;
    if ((events & PausedEvent) && CanHideCat(self)) {
        if (!self->hidden)
            ResetPetMotionForHiding(self);
        self->hidden = true;
    } else {
        if (!(events & PausedEvent)) {
            if (self->hidden)
                self->Restore();
            if (events & MinuteEvent) {
                if (self->state == 18) {
                    if (self->timer < self->interval)
                        ++self->timer;
                } else if (self->state != 28 && self->timer != 0) {
                    --self->timer;
                }
            }
            if (events & HourEvent) {
                if (self->limit > self->elapsed)
                    ++self->elapsed;
                else
                    self->expired = false;
            }
        }
        self->hidden = false;
        if (gSceneController->currentScene != 39)
            result = (self->*lbl_802C6CE0[self->state].handlers[0])(events);
        if (self->state == 18 || self->state == 19 || self->state == 20 || self->state == 28)
            self->status.SetPosition(gSaveGame->positions[0]);
        SetActorLocation(self, self->status.room, &self->status.position);
        self->direction = self->status.direction;
        AwlSetPetLocation(self->id, self->status.room, self->status.position, self->status.direction);
    }
    if (self->status.room == gSceneController->currentMode)
        gTasks->UpdateQueue::Register(self, 0x1020);
    return result;
}
#else
s32 BeginCatActorUpdate(VariantTask* self, u32 events) {
    s32 result = 0;
    if (events & 0x800) {
        if (!CanHideCat(self)) {
            if (gSceneController->mode != 39)
                result = (self->*lbl_802C6CE0[self->stateIndex].handlers[0])(events);
            self->path.hidden = false;
        } else if (IsActorControlledByEvent(gEventManager + 0x60, self->model->id) == 1) {
            self->Hide();
            result = 0;
        } else {
            self->Hide();
            result = 0;
        }
    } else {
        if (self->path.hidden == true)
            self->Restore();
        self->path.hidden = false;
        if (events & 4) {
            if (self->stateIndex == 18) {
                if (self->counter < self->limit)
                    ++self->counter;
            } else if (self->stateIndex != 28 && self->counter != 0) {
                --self->counter;
            }
        }
        if (events & 8) {
            if (self->duration > self->elapsed)
                ++self->elapsed;
            else if (self->field1FD == true)
                self->field1FD = false;
        }
        if (gSceneController->mode != 39)
            result = (self->*lbl_802C6CE0[self->stateIndex].handlers[0])(events);
    }
    if (!self->path.hidden) {
        switch (self->stateIndex) {
        case 18:
        case 19:
        case 20:
        case 28:
            self->path.SetPosition(gSaveGame->positions[0]);
            break;
        }
        self->SyncLocation(self->path.position);
        self->transform.direction = self->path.Direction();
        gSaveGame->SetLocation(self->actorId, self->path.room, self->path.position);
        gSaveGame->SetDirection(self->actorId, self->path.direction);
    }
    RoomId playerRoom = gSceneController->room;
    if (self->path.room == playerRoom)
        gTasks->UpdateQueue::Register(self, 0x1020);
    return result;
}

#endif

void TrackActorPathTarget(ActorPath* self, ActorIndex actor) {
    self->tracking = 1;
    self->trackedId = actor;
#ifdef AWL_HOST
    self->targetRoom = gSaveGame->rooms[self->trackedId];
    self->target = gSaveGame->positions[self->trackedId];
#else
    self->targetRoom = gSaveGame->Room(self->trackedId);
    self->target = gSaveGame->Position(self->trackedId);
#endif
}

bool AdvanceActorPath(ActorPath* self, u8 checkFarm) {
    if (self->arrived)
        return false;

    Vec delta, previous, position, target;
    Vec* destination;
    f32 threshold;
    if (self->tracking == 1) {
        destination = &self->position;
        position = self->position;
#ifdef AWL_HOST
        target = gSaveGame->positions[self->trackedId];
#else
        target = gSaveGame->Position(self->trackedId);
#endif
        threshold = 1.0f;
    } else {
        threshold = self->speed;
        destination = &self->target;
        position = self->position;
        target = self->target;
    }
    previous = position;
    PSVECSubtract(&target, &position, &delta);
    delta.y = 0.0f;
    if (PSVECMag(&delta) <= threshold) {
        position = *destination;
        self->arrived = true;
    } else {
        PSVECNormalize(&delta, &delta);
        self->SetDirection(delta);
        self->SetTargetDirection(delta);
        PSVECScale(&delta, &delta, self->speed);
        PSVECAdd(&position, &delta, &position);
        self->arrived = false;
    }
    if (checkFarm == 1 && self->room == 1) {
        if (gMapWorld->InFarm(self->room, &self->position) == true) {
            if (!gMapWorld->InFarm(self->room, &position))
                return false;
        } else {
            if (156.4f > self->position.x) {
                self->target.x = 162.3f;
                self->target.z = 154.1f;
                self->target.y = gMapWorld->RoomHeight(self->room, &self->position);
            } else {
                self->target.x = 193.5f;
                self->target.z = 157.0f;
                self->target.y = gMapWorld->RoomHeight(self->room, &self->position);
            }
            PSVECSubtract(&self->target, &self->position, &self->direction);
            self->SetTargetDirection(self->direction);
            self->heading = self->targetHeading;
            self->arrived = false;
        }
    }
    if (self->object) {
        if (gMapWorld->CameraRegion(self->room, &position) != -1 &&
            (gMapWorld->CameraRegion(self->room, &self->position) == -1 ||
             gMapWorld->CameraRegion(self->room, &self->target) != -1))
            return false;
        self->object->Move(&self->position, &previous, &position);
        if (self->position.x != position.x || self->position.z != position.z)
            return false;
        return true;
    }
    self->position = position;
    self->position.y = gMapWorld->RoomHeight(self->room, &position);
    return false;
}
}
