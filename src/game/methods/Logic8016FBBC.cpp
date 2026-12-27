#include "game/ActorTarget.h"
#include "game/Task.h"
#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Item.h"
#include "game/Camera.h"

#ifdef AWL_HOST
#include "game/FishingTask.h"
#include "game/FieldEvent.h"

typedef BobberMotion FishingMotion;
typedef StoredResidentSlot FishingModel;
struct ItemMessage : FieldEvent {};

s32 FishingTask::Receive(ItemMessage* message) {
    FieldStateEvent event(*message);
    return (this->*farmWorkStatesTable[state].handlers[3])(&event);
}

void FishingTask::GetTarget(TargetId* target) {
    target->kind = 0x33;
    target->index = -1;
}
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
    s32 stateIndex;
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
void ResetActorPath(FishingMotion*);
void PositionFishingBobberAtPlayer(FishingTask*);
void SetItemSymbolModel(const ItemInfo**, GplInstance**);
void ChangeFishingBobberState(FishingTask*, s32);
void ReleaseFishModelResources();
void DrawActorDisplay(FishingModel*);
MtxPtr GetCameraView(Camera*);
void PSMTXTrans(MtxPtr, f32, f32, f32);
}

FishingTask::FishingTask()
#ifdef AWL_HOST
    : previousState(11), phase(0), wait(0), turn(false), verticalStep(0.0f), range(0.0f) {
#else
    : PositionedActor(0x42, 1, 0), model(NULL), mode(0), field270(0), field274(0), itemId(0x4F4),
      stateIndex(11), previous(11) {
#endif
    ResetActorPath(&motion);
    PositionFishingBobberAtPlayer(this);
    s32 id = itemId;
    const ItemInfo* item = itemTable;
    item += id;
    SetItemSymbolModel(&item, &model);
    Vec point = motion.position;
#ifdef AWL_HOST
    ItemGroup59::SetLocation(motion.room, &point);
    direction = motion.Direction();
#else
    ActorLink<2>::SetLocation(motion.roomId, &point);
    transform.direction = motion.Direction();
#endif
    ChangeFishingBobberState(this, 0);
}

FishingTask::~FishingTask() {
    if (model) {
        ReleaseDisplayObject(&model);
        model = NULL;
    }
    ReleaseFishModelResources();
    actor.Release();
}

extern "C" {
s32 QueueFishingTaskDraw(FishingTask* self) {
    Vec minimum = {-1.0f, 0.0f, -1.0f};
    Vec maximum = {1.0f, 2.0f, 1.0f};
    switch (self->mode) {
    case 3:
        break;
    case 0:
        return 0;
    case 2:
#ifdef AWL_HOST
        if (!self->actor.Update(&self->motion.position, &self->motion.direction, &minimum, &maximum,
                                0.0f))
#else
        if (!self->actor.Prepare(self->motion.position, self->motion.direction, &minimum, &maximum,
                                 0.0f))
#endif
            return 0;
        break;
    }
    gTasks->DrawQueue::Register(self, 0x2003);
    return 0;
}

static inline void DrawBobber(FishingTask* self) {
    Vec point = self->motion.position;
    PSMTXTrans(self->model->Matrix(), point.x, point.y, point.z);
    self->model->Draw(GetCameraView(gCamera), 0);
}

s32 DrawFishingTask(FishingTask* self) {
    switch (self->mode) {
    case 0:
        break;
    case 1:
        DrawBobber(self);
        break;
    case 2:
        DrawActorDisplay(&self->actor);
        break;
    case 3:
        DrawBobber(self);
        DrawActorDisplay(&self->actor);
        break;
    }
    return 0;
}
}
