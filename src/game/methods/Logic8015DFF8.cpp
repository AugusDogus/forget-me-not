#include "game/PetSave.h"
#include "game/Field.h"
#include "game/MapWorld.h"
#include "game/Task.h"

struct EventSource {
    virtual ~EventSource() {}

    virtual s32 Handle(void*);
};

struct ActorEvents : EventSource {
    ActorEvents() : first(-1), second(-1), third(-1) {}

    virtual ~ActorEvents() {}

    virtual void Query(void*);
    s32 first;
    s32 second;
    s32 third;
};

template <int N> struct ActorLink : ListNode<ActorLink<N> >, virtual ActorEvents {
    virtual ~ActorLink();
};

struct ActorBase : ActorLink<0>, ActorLink<1>, ActorLink<2> {
    ActorBase(s32 id, s32 kind, s32 flags);
    virtual ~ActorBase();
    u8 field48[4];
    Vec position;
    Vec heading;
    s32 room;
    f32 cosAngle;
    f32 radiusSquared;
};

struct PetController;

struct PetMapObject : MapObjectBase {
    PetMapObject() : pose(NULL) {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);
    PetController* pose;
};

struct PetArc {
    Vec position;
    Vec velocity;
    Vec acceleration;
    f32 speed;
    bool active;
    s32 timer;
    s32 interval;

    PetArc()
        : position(origin), velocity(origin), acceleration(origin), speed(0.2f), active(true),
          timer(0), interval(0) {}
};

struct PetController : ActorBase, Task {
    PetController(s32 modelId, s32 actor, bool persistent, u8 index);
    virtual ~PetController();
    virtual s32 BeginUpdate(u32 events);
    virtual s32 EndUpdate(u32 events);
    virtual s32 Tick(u32 events);
    virtual s32 LateUpdate(u32 events);
    virtual s32 Draw(u32 events);
    virtual s32 Handle(void* event);
    virtual void Query(void* result);

    s32 id;
    void* model;
    PetMapObject object;
    bool saved;
    s32 mode;
    s32 phase;
    Vec point;
    Vec target;
    s32 field120;
    Vec step;
    Vec offset;
    f32 speed;
    PetArc arc;
    u32 frames;
    s32 animation;
    s32 animationMode;
    f32 rate;
    s32 variation;
    PetPose status;
    bool hidden;
    s32 state;
    s32 field64;
    s32 field68;
    s32 timer;
    s32 interval;
    u32 elapsed;
    u32 limit;
    u8 variant;
    bool expired;
    bool field1FE;
    GameTime time;

    void Load(const PetSave& pet);
};

struct PetActorState {
    u8 data[0x3EC];
    s32 field3EC;
    u8 data3F0[0x414 - 0x3F0];
    PetSave pets[2];
};

struct PetGameData {
    u8 data[0x11CC8];
    s32 carried;
    u8 data11CCC[0x14D50 - 0x11CCC];
    PetSave pet;
    u8 data14DE4[0x29C78 - 0x14DE4];
    Vec positions[65];
    Vec headings[65];
    s32 rooms[65];
};

extern "C" {
extern PetActorState* gRuntimeState;
extern PetGameData* gSaveGame;
extern void* gResidentManager;
void ResetActorPath(PetPose*);
void AdvanceCatTimers(PetController*);
bool SetActorLocation(ActorLink<2>&, s32, const Vec&);
void* GetCatModelSlot(void*, s32);
void LoadCatModelSlot(void*, s32);
void SetActorPathCollider(PetPose*, MapObjectBase*);
s32 CalculateActorPathHeading(PetPose*, Vec);
void SetPetMotionState(PetController*, s32, s32, s32);
f64 cos(f64);
}

inline void PetController::Load(const PetSave& pet) {
    status = pet.status;
    hidden = pet.hidden;
    state = pet.state;
    field64 = pet.field64;
    field68 = pet.field68;
    timer = pet.timer;
    interval = pet.interval;
    expired = pet.expired;
    elapsed = pet.elapsed;
    limit = pet.limit;
    time = pet.time;
    field1FE = pet.field7D;
    variant = pet.variant;
}

static inline void SetDirection(PetPose& pose, Vec value) {
    pose.direction = value;
    pose.angle = CalculateActorPathHeading(&pose, value);
}

static inline Vec Position(const PetPose& pose) {
    return pose.position;
}

static inline Vec Direction(const PetPose& pose) {
    return pose.direction;
}

PetController::PetController(s32 modelId, s32 actor, bool persistent, u8 index)
    : ActorBase(actor, 1, 0), object(), saved(persistent) {
    id = modelId;
    ResetActorPath(&status);
    if (saved) {
        Load(gSaveGame->pet);
    } else {
        Load(gRuntimeState->pets[index]);
    }
    Vec adjusted = Position(status);
    adjusted.y = gMapWorld->RoomHeight(status.room, &adjusted);
    status.SetPosition(adjusted);
    AdvanceCatTimers(this);
    mode = 0;
    phase = 1;
    point = origin;
    target = origin;
    step = origin;
    offset = origin;
    speed = 0.0f;
    frames = 0;
    animation = 0;
    animationMode = 0;
    variation = 0;
    rate = 1.0f;
    SetActorLocation(*this, status.room, Position(status));
    heading = Direction(status);
    model = GetCatModelSlot(gResidentManager, id);
    LoadCatModelSlot(model, id);
    object.ConfigureById(id);
    object.pose = this;
    object.Attach();
    SetActorPathCollider(&status, &object);

    s32 carried = gSaveGame->carried;
    if ((carried == 60 && id == 43) || (carried == 58 && id == 41) || (carried == 59 && id == 42)) {
        gRuntimeState->field3EC = Field<s32>(model, 0x14);
        status.room = gSaveGame->rooms[0];
        SetDirection(status, gSaveGame->headings[0]);
        status.SetPosition(gSaveGame->positions[0]);
        state = 35;
        SetPetMotionState(this, 18, 10, 10);
        SetActorLocation(*this, status.room, Position(status));
        heading = Direction(status);
    } else {
        s32 previous = state;
        state = 35;
        SetPetMotionState(this, previous, 10, 10);
    }
    cosAngle = cos(3.14159274f);
}
