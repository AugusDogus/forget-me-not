#include "game/ActorTarget.h"
#include "game/RoomGroup.h"
#include "game/Task.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Item.h"
#include "game/Camera.h"
#include "game/State.h"

#ifdef AWL_HOST
#include "game/FishingTask.h"
#include "game/Scene.h"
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

struct FishingModelDraw : DrawTask {
    s32 field18;
    virtual s32 Draw(u32);
};

struct FishingModelData {
    u8 field00[0x28];
    FishingModelDraw draw;
};

struct FishingAnimation {
    u8 field00[0xD8];
    ~FishingAnimation();
};

struct FishingModelState {
    u8 field00[0x1C];
    ~FishingModelState();
};

struct FishingModelInterface {
    virtual void Release() = 0;
    virtual void Update() = 0;
    virtual bool Prepare(Vec, Vec, const Vec*, const Vec*, f32) = 0;
};

struct FishingModelBase : FishingModelInterface {
    u8 field04[0xC];
    FishingModelData data;
    FishingAnimation animation;
    u8 field12C[0x34];
    FishingModelState state;

    FishingModelBase();
    virtual void Release();
    virtual void Update();
    virtual bool Prepare(Vec, Vec, const Vec*, const Vec*, f32);
};

struct FishingModelPart {
    u8 data[0x30];
    FishingModelPart();
    ~FishingModelPart();
};

struct FishingModel : FishingModelBase {
    FishingModelPart parts[1];

    virtual void Release();
    virtual void Update();
    virtual bool Prepare(Vec, Vec, const Vec*, const Vec*, f32);
};

struct FishingMotion {
    s32 roomId;
    Vec position;
    Vec direction;
    s32 targetRoom;
    Vec target;
    Vec targetDirection;
    f32 speed;
    bool field3C;
    bool field3D;
    s32 field40;
    s32 heading;
    s32 castDirection;
    s32 field4C;
    s32 field50;
    bool onWater;

    FishingMotion()
        : roomId(1), position(origin), direction(unitZ), targetRoom(1), target(origin),
          targetDirection(unitZ), speed(0.1f), field3C(true), field3D(true), field40(0), heading(0),
          castDirection(0), field50(-1), onWater(false) {}

    ~FishingMotion();

    Vec Direction() const {
        return direction;
    }
};

struct FishingCast {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool landed;
    s32 field2C;
    s32 field30;

    FishingCast()
        : position(origin), velocity(origin), acceleration(origin), speed(0.2f), landed(true),
          field2C(0), field30(0) {}
};

struct FishingTask : PositionedActor, Task {
    GplInstance* model;
    FishingModel actor;
    s32 mode;
    s32 field270;
    s32 field274;
    s32 itemId;
    s32 state;
    s32 previous;
    FishingMotion motion;
    FishingCast cast;
    s32 phase;
    s32 wait;
    u8 field318[8];
    f32 range;

    FishingTask();
    ~FishingTask();
    virtual s32 BeginUpdate(u32);
    virtual s32 Tick(u32);
    virtual s32 EndUpdate(u32);
    virtual s32 LateUpdate(u32);
    virtual s32 Draw(u32);
    virtual void Describe(void*);
    virtual void OnEvent(void*);
};
#endif

extern "C" {
#ifndef AWL_HOST
struct CurrentRoom {
    u8 field00[0x68];
    RoomId id;
};

extern CurrentRoom* gSceneController;
extern StateEntry<FishingTask, 5> lbl_802C8FA0[];
#endif

static inline void SetLocation(FishingTask* self, Vec point) {
#ifdef AWL_HOST
    self->ItemGroup59::SetLocation(self->motion.room, &point);
#else
    self->ActorLink<2>::SetLocation(self->motion.roomId, &point);
#endif
}

s32 BeginFishingTaskUpdate(FishingTask* self, StateEvent* event) {
#ifdef AWL_HOST
    s32 result = (self->*farmWorkStatesTable[self->state].handlers[0])(event);
#else
    s32 result = (self->*lbl_802C8FA0[self->state].handlers[0])(event);
#endif
    if (self->mode == 2) {
#ifdef AWL_HOST
        self->actor.Advance();
#else
        self->actor.Update();
#endif
        if (self->state == 6) {
            Mtx rotation;
            Vec facing = self->motion.direction;
            PSMTXRotRad(rotation, 'x', 1.57079637f);
            PSMTXMultVec(rotation, &facing, &facing);
            SetLocation(self, self->motion.position);
#ifdef AWL_HOST
            self->direction = facing;
#else
            self->transform.direction = facing;
#endif
        } else {
            SetLocation(self, self->motion.position);
#ifdef AWL_HOST
            self->direction = self->motion.Direction();
#else
            self->transform.direction = self->motion.Direction();
#endif
        }
    } else {
        SetLocation(self, self->motion.position);
#ifdef AWL_HOST
        self->direction = self->motion.Direction();
#else
        self->transform.direction = self->motion.Direction();
#endif
    }
#ifdef AWL_HOST
    if (self->motion.room == gSceneController->currentMode)
#else
    RoomId currentRoom = gSceneController->id;
    if (self->motion.roomId == currentRoom)
#endif
        gTasks->UpdateQueue::Register(self, 0x1020);
    return result;
}
}
