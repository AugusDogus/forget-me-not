#include "game/MapObject.h"
#include "game/Scene.h"
#include "game/Task.h"
#include "game/GameTime.h"
#include "game/Directions.h"
#include "game/VectorMath.h"

struct RoomInteraction {
    virtual ~RoomInteraction() {}

    virtual s32 Interact(u32 events);
};

struct RoomInteractionIds : RoomInteraction {
    RoomInteractionIds() {
        ids[0] = -1;
        ids[1] = -1;
        ids[2] = -1;
    }

    virtual ~RoomInteractionIds() {}

    virtual void GetIds(s32* ids);
    s32 ids[3];
};

template <int Index>
struct RoomObjectLink : ListNode<RoomObjectLink<Index> >, virtual RoomInteractionIds {
    virtual ~RoomObjectLink();
};

struct RoomMapObject : RoomObjectLink<0>, RoomObjectLink<1>, RoomObjectLink<2> {
    RoomMapObject(s32 id, bool collidable, bool hidden);
    virtual ~RoomMapObject();

    u8 field48[4];
    Vec position;
    Vec heading;
    s32 kind;
    f32 field68;
    f32 field6C;
};

struct RoomModelInterface {
    virtual void Release();
};

struct RoomCollision : MapObjectBase {
    RoomCollision() : pose(NULL) {}

    virtual ~RoomCollision() {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    RoomMapObject* pose;
};

struct RoomMovement {
    RoomMovement()
        : map(1), position(origin), heading(unitZ), goalMap(1), goalPosition(origin),
          goalHeading(unitZ), speed(0.1f), moving(true), turning(true), angle(0), savedAngle(0),
          targetAngle(0), actor(-1) {}

    ~RoomMovement();
    s32 map;
    Vec position;
    Vec heading;
    s32 goalMap;
    Vec goalPosition;
    Vec goalHeading;
    f32 speed;
    bool moving;
    bool turning;
    s32 angle;
    s32 savedAngle;
    s32 targetAngle;
    RoomCollision* collision;
    s32 actor;
};

struct RoomCharacterTask : RoomMapObject, Task {
    RoomCharacterTask(s32 id, s32 objectId);
    virtual ~RoomCharacterTask();
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    s32 Interact(u32 events);
    void GetIds(s32* ids);

    RoomModelInterface* model;
    s32 fieldC0;
    s32 id;
    s32 slot;
    s32 state;
    s32 previous;
    RoomMovement movement;
    RoomCollision collision;
    GameTime deadline;
    u8 field168[0x14];
};

struct RoomPropTask : RoomMapObject, Task {
    RoomPropTask();
    virtual ~RoomPropTask();
    s32 BeginUpdate(u32 events);
    s32 Tick(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    s32 Interact(u32 events);
    void GetIds(s32* ids);

    RoomModelInterface* model;
    s32 state;
    RoomCollision collision;
};

struct CharacterLocations {
    u8 fields[0x29C78];
    Vec positions[65];
    Vec headings[65];
    s32 maps[65];

    void SavePosition(s32 id, s32 map, const Vec& point) {
        maps[id] = map;
        positions[id] = point;
    }
};

struct PlacementEvent;
template <class T> struct RoomState {
    s32 (T::*enter)();
    s32 (T::*begin)(u32);
    s32 (T::*tick)(u32);
    s32 (T::*end)(u32);
    s32 (T::*interact)(const PlacementEvent&);
};

extern "C" {
void* __memcpy(void*, const void*, u32);
extern RoomState<RoomCharacterTask> lbl_3_data_795C[];
extern SceneController* gSceneController;
extern void* gResidentManager;
extern CharacterLocations* gSaveGame;
RoomModelInterface* FindSelectedResidentModel(void*, s32, s32);
void InitializeActorDisplay(RoomModelInterface*, s32, s32);
s32 SetActorLocation(RoomObjectLink<2>&, s32, const Vec*);
void ResetActorPath(RoomMovement*);
void SetActorPathCollider(RoomMovement*, RoomCollision*);
void AssignRoomCharacterSlot(RoomCharacterTask*);
void InitializeRoomCharacterPlacement(RoomCharacterTask*);
void ChooseRoomCharacterIdleState(RoomCharacterTask*);
void EnterRoomPropState(RoomPropTask*, s32);
f64 cos(f64);
}

RoomCharacterTask::RoomCharacterTask(s32 actor, s32 objectId)
    : RoomMapObject(objectId, true, false), id(actor) {
    AssignRoomCharacterSlot(this);
    ResetActorPath(&movement);
    InitializeRoomCharacterPlacement(this);
    Vec point = movement.position;
    SetActorLocation(*this, movement.map, &point);
    Vec facing = movement.heading;
    CopyVector(&heading, &facing);
    model = FindSelectedResidentModel(gResidentManager, id, 0);
    InitializeActorDisplay(model, id, -1);
    collision.ConfigureById(id);
    collision.pose = this;
    collision.Attach();
    SetActorPathCollider(&movement, &collision);
    state = 0;
    ChooseRoomCharacterIdleState(this);
    field68 = cos(3.1415927f);
}

RoomCharacterTask::~RoomCharacterTask() {
    collision.Detach();
    model->Release();
}

RoomPropTask::RoomPropTask()
    : RoomMapObject(0x26, false, false), model(FindSelectedResidentModel(gResidentManager, 0x25, 0)) {
    CharacterLocations* save = gSaveGame;
    SetActorLocation(*this, save->maps[0x25], &save->positions[0x25]);
    CopyVector(&heading, &save->headings[0x25]);
    field6C = 2.25f;
    field68 = cos(3.1415927f);
    EnterRoomPropState(this, 0);
    collision.ConfigureById(0x25);
    collision.pose = this;
    collision.Attach();
}

static inline int CurrentMap(const SceneController* scene) {
    return scene->currentMode;
}

s32 RoomCharacterTask::BeginUpdate(u32 events) {
    s32 result = (this->*lbl_3_data_795C[state].begin)(events);

    Vec point = movement.position;
    SetActorLocation(*this, movement.map, &point);
    Vec facing = movement.heading;
    CopyVector(&heading, &facing);

    Vec location = movement.position;
    gSaveGame->SavePosition(id, movement.map, location);

    // The actor index is read between the word copies of the heading.
    Vec direction;
    __memcpy(&direction.x, &movement.heading.x, sizeof(f32));
    const s32 actor = id;
    __memcpy(&direction.y, &movement.heading.y, sizeof(f32));
    __memcpy(&direction.z, &movement.heading.z, sizeof(f32));
    CharacterLocations* save = gSaveGame;
    save->headings[actor] = direction;

    if (CurrentMap(gSceneController) == movement.map) {
        gTasks->UpdateQueue::Register(this, 0x1020);
    }
    return result;
}
