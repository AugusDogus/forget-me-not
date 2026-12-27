#include "game/Directions.h"
#include "game/DisplayObject.h"
#include "game/Field.h"
#include "game/FieldActor.inl"
#include "game/MapWorld.h"
#include "game/RoomGroup.h"
#include "game/Scene.h"

// Named vectors share the compiler data pool with the player virtual tables.
static Vec playerNorth = axisNorth;
static Vec playerSouth = axisSouth;
static Vec playerWest = axisWest;
static Vec playerEast = axisEast;

struct ItemMessage {
    s32 sender;
    s32 type;
    uaddr parameter;
    s32 state;
    s32 item;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ItemMessage(s32 itemId, s32 eventType, s32 senderId, uaddr param)
        : sender(senderId), type(eventType), parameter(param), state(0), item(itemId), target(-1),
          index(-1), object(0), position(origin), angle(0.0f) {}

    virtual ~ItemMessage() {}
};

struct ItemLocation {
    s32 room;
    Vec position;
    Vec direction;
    u8 reserved[4];
};

#ifdef AWL_HOST
#include "game/PlayerActor.h"
#include "game/FieldView.h"
#include "game/EventInterpreter.h"
#include "game/ResidentSlots.h"
#include "game/RuntimeState.h"
#include "game/SaveGame.h"
#include "game/MapObject.inl"
#else
struct PlayerActor;

struct PlayerMapObject : MapObjectBase {
    PlayerMapObject() : pose(NULL) {}

    ~PlayerMapObject() {}

    void Attach();
    void Detach();
    s32 Kind();
    Vec* Position();
    Vec* Heading();
    void Matrices(Mtx world, Mtx inv);

    PlayerActor* pose;
};

#include "game/MapObject.inl"

struct PlayerActorOverlay : Task {
    PlayerActorOverlay();
    virtual ~PlayerActorOverlay();
    s32 BeginUpdate(u32 events);
    u8 data4C[0x127C - 0x4C];
};

struct PlayerEffect {
    PlayerEffect();
    virtual ~PlayerEffect();
    u8 data04[0x98 - 4];
};

struct PlayerActorDisplay {
    virtual void Release() = 0;
    u8 data04[0x14 - 4];
    void* model;
    u8 data18[0x90 - 0x18];
    void* motion;
};

struct PlayerPath {
    virtual ~PlayerPath() {}

    Vec start;
    Vec end;
    f32 distance;

    PlayerPath();
};

struct PlayerActor : PositionedActor, Task {
    PlayerActor();
    virtual ~PlayerActor();
    s32 Tick(u32 events);
    s32 BeginUpdate(u32 events);
    s32 EndUpdate(u32 events);
    s32 LateUpdate(u32 events);
    s32 Draw(u32 events);
    s32 Receive(ItemMessage* event);
    void GetTarget(TargetId* result);

    PlayerActorDisplay* display;
    u8 animation[4];
    s32 motion;
    f32 frame;
    f32 rate;
    Vec* actorPosition;
    Vec* actorHeading;
    void* model;
    PlayerActorOverlay overlay;
    Task* task;
    void* items;
    void* rucksack;
    s32 state;
    s32 timer;
    f32 speed;
    f32 distance;
    Vec movement;
    u8 flag1380;
    u32 events;
    s32 target;
    s32 action;
    s32 index;
    f32 yaw, pitch;
    PlayerEffect effect;
    PlayerPath path;
    GplInstance* primary;
    GplInstance* secondary;
    u8 flag145C;
    Vec start;
    Vec velocity;
    Vec point;
    f32 step;
    u8 enabled;
    s32 field148C, field1490;
    u8 data1494[0x14AC - 0x1494];
    s32 focus;
    s32 field14B0;
    s32 field14B4;
    u8 data14B8[0x14CC - 0x14B8];
    PlayerMapObject linked;
    MapObject object;
};
#endif

extern "C" {
double atan2(double, double);
double cos(double);
#ifdef AWL_HOST
s32 SetActorPosition(ItemGroup59*, Vec*);
s32 SetActorLocation(ItemGroup59*, s32, Vec*);
#else
s32 SetActorPosition(void*, Vec*);
s32 SetActorLocation(void*, s32, Vec*);
#endif
s32 SendActorMessage(ItemMessage*);
void PlaceItemModel(GplInstance**, void*);
void ResolveFieldMovement(MapWorld*, Vec*, const Vec*, const Vec*);
#ifdef AWL_HOST
const MotionStep* SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, u8);
#else
s32 SelectPlayerActionMotion(void*, s32, s32, s32, s32, s32, s32);
#endif
s32 UpdatePlayerRegionCamera(s32, Vec*);
void RefreshPlayerHeldItemModel(void*);
void ChangePlayerState(void*, s32);
#ifdef AWL_HOST
void SetActorDisplayHeldItem(ResidentSlot*, GplInstance*);
void SetActorDisplayHeldModel(ResidentSlot*, ActorModel*);
ResidentSlot* LoadBaseResidentSlot(ResidentSlots*, s32);
ResidentSlot* FindSelectedResidentModel(ResidentSlots*, s32, bool);
void RefreshFieldCameraPlane(FieldView*);
void AdjustFieldCameraForTerrain(FieldView*);
void BeginTurnTowardPoint(TurnController*, const Vec*, const Vec*, const Vec*);
void ChangeMotionSequence(MotionSequence*, const MotionStep*);
void ClearMotionChildAttachment(MotionSequence*);
#else
void SetActorDisplayHeldItem(PlayerActorDisplay*, GplInstance*);
void SetActorDisplayHeldModel(PlayerActorDisplay*, void*);
void LoadBaseResidentSlot(void*, s32);
PlayerActorDisplay* FindSelectedResidentModel(void*, s32, s32);
void RefreshFieldCameraPlane(void*);
void AdjustFieldCameraForTerrain(void*);
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
void ChangeMotionSequence(void*, s32);
void ClearMotionChildAttachment(void*);
#endif
extern u8 lbl_80349100;
#ifdef AWL_HOST
}

static inline bool CanUpdate() {
    return gEventManager->script.Idle();
}
#else
extern void* gRuntimeState;
extern void* gEventManager;
extern u8* gSaveGame;
extern void* gResidentManager;
extern SceneController* gSceneController;
extern void* gFieldView;
}

inline PlayerPath::PlayerPath() : start(unitZ), end(unitZ), distance(0.0f) {
    BeginTurnTowardPoint(this, &unitZ, &origin, &unitZ);
}

static inline u8 CanUpdate() {
    u8 ready = 0;
    if (Field<s32>(gEventManager, 0x680) == -1 && Field<s32>(gEventManager, 0x58C) == 0) {
        ready = 1;
    }
    return ready;
}

struct SavedPose {
    PlayerActorDisplay* display;
    Vec position;
    Vec heading;
};
#endif

PlayerActor::PlayerActor()
#ifdef AWL_HOST
    : PositionedActor(1, 1, 0), display(NULL), motion(), task(NULL), status(&gSaveGame->player),
      rucksack(&gSaveGame->rucksack),
#else
    : PositionedActor(1, 1, 0), display(NULL), motion(0), frame(0.0f), rate(0.0f), actorPosition(NULL),
      actorHeading(NULL), task(NULL), items(gSaveGame + 0x11B80), rucksack(gSaveGame + 0x50),
#endif
#ifdef AWL_HOST
      state(1), targetSpeed(0.0f), speed(0.0f), stick(origin), flag1380(0), events(0), target(0),
#else
      state(1), speed(0.0f), distance(0.0f), movement(origin), flag1380(0), events(0), target(0),
#endif
#ifdef AWL_HOST
      primary(NULL), secondary(NULL), flag145C(0), start(origin),
#else
      action(0x35), index(-1), primary(NULL), secondary(NULL), flag145C(0), start(origin),
#endif
#ifdef AWL_HOST
      velocity(origin), point(origin), step(0.2f), enabled(1), field148C(0), field1490(0), guideTarget(0),
      guideMode(7) {
#else
      velocity(origin), point(origin), step(0.2f), enabled(1), field148C(0), field1490(0), focus(0),
      field14B4(7) {
#endif
#ifdef AWL_HOST
    targetId.kind = 0x35;
    targetId.index = -1;
    BeginTurnTowardPoint(&turn, &unitZ, &origin, &unitZ);
    Vec saved = gSaveGame->positions[0];
#else
    Vec saved = Field<Vec>(gSaveGame, 0x29C78);
#endif
    if (CanUpdate()) {
        ResolveFieldMovement(gMapWorld, &saved, &saved, &saved);
    }
#ifdef AWL_HOST
    SetActorLocation(this, gSceneController->currentMode, &saved);
    direction = gSaveGame->directions[0];
    if (gRuntimeState->field3F3 && gMapWorld->InWestArea(room, &position)) {
#else
    SetActorLocation(&Field<u8>(this, 0x30), gSceneController->currentMode, &saved);
    direction = Field<Vec>(gSaveGame, 0x29F84);
    if (Field<u8>(gRuntimeState, 0x3F3) && gMapWorld->InWestArea(room, &position)) {
#endif
        Vec spawn = {151.0367f, 0.0f, 101.2363f};
        spawn.y = gMapWorld->GroundHeight(&spawn);
#ifdef AWL_HOST
        SetActorPosition(this, &spawn);
#else
        SetActorPosition(&Field<u8>(this, 0x30), &spawn);
#endif
    }
    LoadBaseResidentSlot(gResidentManager, 0);
    display = FindSelectedResidentModel(gResidentManager, 0, 0);
#ifdef AWL_HOST
    display->playback.effect = &motion;
#else
    display->motion = &motion;
    display->motion = &motion;
#endif
    if (UpdatePlayerRegionCamera(room, &position) < 0) {
#ifdef AWL_HOST
        FieldView* camera = gFieldView;
#else
        void* camera = gFieldView;
#endif
        f32 angle;
        if (gSceneController->lastScene == 4 || gSceneController->lastScene == 6) {
            angle = atan2(direction.x, direction.z);
        } else {
#ifdef AWL_HOST
            angle = gRuntimeState->field570;
        }
        camera->SetYaw(angle);
        camera->settings.position = position;
#else
            angle = Field<f32>(gRuntimeState, 0x570);
        }
        if (Field<u8>(camera, 0x98)) {
            Field<f32>(camera, 0x1C) = angle;
        }
        Field<Vec>(camera, 0) = position;
#endif
        RefreshFieldCameraPlane(camera);
        AdjustFieldCameraForTerrain(camera);
    }
#ifdef AWL_HOST
    gRuntimeState->field3E8 = &display->playback;
    gRuntimeState->field3E4 = display->resources.model;
    motion.position = &position;
    motion.direction = &direction;
    motion.model = display->resources.model;
#else
    Vec* pos = &position;
    Field<void*>(gRuntimeState, 0x3E8) = &Field<u8>(display, 0x54);
    Vec* dir = &direction;
    Field<void*>(gRuntimeState, 0x3E4) = display->model;
    actorPosition = pos;
    actorHeading = dir;
    model = display->model;
#endif
    cosine = cos(3.14159274f);
    linked.ConfigureDefault();
#ifdef AWL_HOST
    linked.actor = this;
#else
    linked.pose = this;
#endif
    gMapWorld->AppendExtra(&linked);
    PlaceItemModel(&primary, NULL);
    PlaceItemModel(&secondary, NULL);
    RefreshPlayerHeldItemModel(this);
#ifdef AWL_HOST
    switch (status->carried) {
#else
    switch (Field<s32>(items, 0x148)) {
#endif
    case 0x3A:
    case 0x3B: {
        bool outside = !RoomGroup(0x10).Contains(room);
        if (outside) {
#ifdef AWL_HOST
            status->carried = 0;
#else
            Field<s32>(items, 0x148) = 0;
#endif
        }
        break;
    }
    }

    if (CanUpdate()) {
#ifdef AWL_HOST
        if (gRuntimeState->field3F2) {
            SetActorDisplayHeldModel(gRuntimeState->field3BC, display->resources.model);
            u8 key = lbl_80349100;
            ChangeMotionSequence(gRuntimeState->field3E8, SelectPlayerActionMotion(&key, 0x4F, 0x35, 0, 0, 4, 0));
            linked.enabled = 0;
            SetActorPosition(this, &gRuntimeState->start);
            direction = gRuntimeState->end;
#else
        if (Field<u8>(gRuntimeState, 0x3F2)) {
            SetActorDisplayHeldModel(Field<SavedPose>(gRuntimeState, 0x3BC).display, display->model);
            u8 key = lbl_80349100;
            void* player = gRuntimeState;
            ChangeMotionSequence(Field<void*>(player, 0x3E8), SelectPlayerActionMotion(&key, 0x4F, 0x35, 0, 0, 4, 0));
            Field<u8>(this, 0x14E0) = 0;
            SavedPose& pose = Field<SavedPose>(gRuntimeState, 0x3BC);
            SetActorPosition(&Field<u8>(this, 0x30), &pose.position);
            direction = pose.heading;
#endif
        } else if (!IsEmpty(primary)) {
            SetActorDisplayHeldItem(display, primary);
#ifdef AWL_HOST
        } else if (status->carried) {
            ItemLocation location = {gSaveGame->rooms[0], gSaveGame->positions[0], gSaveGame->directions[0]};
            ItemMessage event(status->carried, 0x1F, id, reinterpret_cast<uaddr>(&location));
            SendActorMessage(&event);
            SetActorDisplayHeldModel(display, gRuntimeState->carriedModel);
#else
        } else if (Field<s32>(items, 0x148)) {
            ItemLocation location;
            u8* data = gSaveGame;
            location.room = Field<s32>(data, 0x2A290);
            location.position = Field<Vec>(data, 0x29C78);
            location.direction = Field<Vec>(data, 0x29F84);
            {
                ItemMessage event(Field<s32>(items, 0x148), 0x1F,
                                  Field<s32>(Field<void*>(this, 0x14), 4),
                                  reinterpret_cast<uaddr>(&location));
                SendActorMessage(&event);
            }
            SetActorDisplayHeldModel(display, Field<void*>(gRuntimeState, 0x3EC));
#endif
        }
        ChangePlayerState(this, 0x29);
    } else {
        ChangePlayerState(this, 0xF);
    }
}

PlayerActor::~PlayerActor() {
#ifdef AWL_HOST
    if (gRuntimeState->field3BC) {
        ClearMotionChildAttachment(&gRuntimeState->field3BC->playback);
    }
    ClearMotionChildAttachment(&display->playback);
#else
    u8* other = Field<u8*>(gRuntimeState, 0x3BC);
    if (other) {
        ClearMotionChildAttachment(other + 0x54);
    }
    ClearMotionChildAttachment(&Field<u8>(display, 0x54));
#endif
    ReleaseDisplayObject(&primary);
    primary = NULL;
    ReleaseDisplayObject(&secondary);
    secondary = NULL;
    display->Release();
    linked.Detach();
#ifdef AWL_HOST
    gRuntimeState->field570 = gFieldView->settings.rotation.y;
#else
    Field<f32>(gRuntimeState, 0x570) = Field<f32>(gFieldView, 0x1C);
#endif
}

#ifdef AWL_HOST
#include "game/Memory.h"
#include "sdk/world.h"

Task* AwlCreateWorldPlayer() {
    return new ("SceneWorldMap.cpp", 135) PlayerActor;
}
#endif
