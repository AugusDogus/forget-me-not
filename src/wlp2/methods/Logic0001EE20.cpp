#include "game/Directions.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#include "game/Scene.h"
#include "game/State.h"
#include "game/VectorMath.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldEvent.h"
#include "game/SaveGame.h"
#include "wlp2/states/RoomStates8040E9F8.h"
#include "wlp2/states/RoomStates8040FB78.h"
typedef RoomStates8040E9F8 RoomCharacter;
typedef RoomStates8040FB78 RoomProp;
typedef FieldEvent PlacementEvent;
#else
struct RoomModel {
    virtual void Release();
    virtual void Update();
    virtual bool Visible(const Vec&, const Vec&, Vec, Vec, f32);
    s32 id;
};

struct RoomActorIds {
    virtual ~RoomActorIds();
    s32 id;
};

struct RoomPose : VirtualPrefix<0x10> {
    virtual ~RoomPose();
    RoomActorIds* ids;
    u8 field18[0x34];
    Vec position;
    Vec heading;
    s32 map;
    f32 field68, field6C;
};

struct RoomProp : RoomPose, Task {
    s32 BeginUpdate(u32);
    RoomModel* model;
    s32 state;
};

struct CharacterModel {
    virtual void Release();
    virtual void Update();
    virtual bool Visible(Vec, Vec, const Vec&, const Vec&, f32);
    s32 id;
};

struct RoomCharacter : RoomPose, Task {
    s32 BeginUpdate(u32);
    CharacterModel* model;
    s32 fieldC0;
    s32 id, slot;
    s32 state, previous;
    s32 currentMap;
    Vec currentPosition;
    Vec currentHeading;
    u8 fieldF0[0x70];
    GameTime deadline;
};

struct RoomPlacement {
    s32 map;
    Vec position;
    Vec heading;
};

struct PlacementEvent {
    u32 field00;
    s32 kind;
    const RoomPlacement* placement;
};

struct CharacterLocations {
    u8 fields[0x29C78];
    Vec positions[65];
    Vec headings[65];
    s32 maps[65];
};

#endif

struct DurationRange {
    s32 min, max;
};

#ifndef AWL_HOST
struct RoomAction {
    RoomAction(s32 action, s32 type, s32 target)
        : action(action), type(type), field08(0), field0C(0), target(target), field14(-1),
          field18(-1), field1C(0), position(origin), radius(0.0f) {}

    s32 action;
    s32 type;
    s32 field08, field0C;
    s32 target;
    s32 field14, field18, field1C;
    Vec position;
    f32 radius;

    virtual ~RoomAction() {}
};

template <class T> struct RoomState {
    s32 (T::*enter)();
    s32 (T::*begin)(u32);
    s32 (T::*tick)(u32);
    s32 (T::*end)(u32);
    s32 (T::*interact)(const PlacementEvent&);
};

#endif

extern "C" {
#ifndef AWL_HOST
extern RoomState<RoomProp> lbl_3_data_7C70[];
extern RoomState<RoomCharacter> lbl_3_data_795C[];
#endif
extern const DurationRange lbl_3_rodata_1B24[] = {
    {4, 6}, {1, 1}, {1, 1}, {1, 1}, {1, 1}, {4, 6}, {2, 4}, {2, 4}, {3, 5},
};
#ifdef AWL_HOST
bool IsActorControlledByEvent(EventInterpreter*, s32);
s32 SetActorLocation(ItemGroup59&, s32, const Vec*);
#else
extern CharacterLocations* gSaveGame;
extern u8* gEventManager;
extern SceneController* gSceneController;
bool IsActorControlledByEvent(void*, s32);
void SetActorLocation(void*, s32, const Vec*);
s32 SendActorMessage(const RoomAction&);
#endif

static inline int CurrentMap(const SceneController* scene) {
    return scene->currentMode;
}

s32 BeginRoomPropUpdate(RoomProp* self, u32 events) {
#ifdef AWL_HOST
    if (IsActorControlledByEvent(&gEventManager->script, 0x25) ||
        CurrentMap(gSceneController) != self->room) {
        return 0;
    }
    gTasks->UpdateQueue::Register(self, 0x1025);
    return (self->*roomStates8040FB78Table[self->state].handlers[0])(NULL);
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, 0x25)) {
        return 0;
    }
    if (CurrentMap(gSceneController) != self->map) {
        return 0;
    }
    gTasks->UpdateQueue::Register(self, 0x1025);
    return (self->*lbl_3_data_7C70[self->state].begin)(events);
#endif
}

extern const Vec lbl_3_rodata_1BA8;
extern const Vec lbl_3_rodata_1BB4;

s32 QueueVisibleRoomPropDraw(RoomProp* self) {
#ifdef AWL_HOST
    if (!IsActorControlledByEvent(&gEventManager->script, 0x25) &&
        self->model->Update(&self->position, &self->direction, &lbl_3_rodata_1BA8,
                            &lbl_3_rodata_1BB4, 0.0f)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, 0x25)) {
        return 0;
    }
    if (self->model->Visible(self->position, self->heading, lbl_3_rodata_1BA8, lbl_3_rodata_1BB4,
                             0.0f)) {
#endif
        gTasks->DrawQueue::Register(self, 0x2003);
    }
    return 0;
}

s32 FinishRoomPropInteraction(RoomProp* self) {
#ifdef AWL_HOST
    NotifyFieldChange(self);
    self->state = 0;
    (self->*roomStates8040FB78Table[0].enter)();
#else
    SendActorMessage(RoomAction(self->ids->id, 0x1C, 1));
    self->state = 0;
    (self->*lbl_3_data_7C70[self->state].enter)();
#endif
    return 0;
}

s32 QueueVisibleRoomCharacterDraw(RoomCharacter* self) {
    Vec min = {-1.0f, 0.0f, -1.0f};
    Vec max = {1.0f, 2.0f, 1.0f};
#ifdef AWL_HOST
    if (!IsActorControlledByEvent(&gEventManager->script, self->id) &&
        self->model->Update(&self->path.position, &self->path.direction, &min, &max, 0.0f)) {
#else
    if (IsActorControlledByEvent(gEventManager + 0x60, self->id)) {
        return 0;
    }
    if (self->model->Visible(self->currentPosition, self->currentHeading, min, max, 0.0f) == true) {
#endif
        gTasks->DrawQueue::Register(self, 0x2003);
    }
    return 0;
}

static inline u32 Duration(const DurationRange& range) {
    s32 last, first;
    first = range.min;
    last = range.max;
    return first + NextRandom() % (last - first + 1);
}

void SetTimedRoomCharacterState(RoomCharacter* self, s32 state) {
    if (state != 10) {
        const DurationRange& range = lbl_3_rodata_1B24[state];
        self->deadline = *gClock;
        self->deadline.AddMinutes(Duration(range));
        self->previous = self->state;
        self->state = state;
        if (self->previous != self->state) {
#ifdef AWL_HOST
            (self->*roomStates8040E9F8Table[self->state].enter)();
#else
            (self->*lbl_3_data_795C[self->state].enter)();
#endif
        }
    }
}
}

static inline s32 HandleActorEvent(RoomCharacter* self, const PlacementEvent& event, s32 actor) {
    switch (event.kind) {
    case 0x2A:
        delete self;
        return 0;
    case 0x29:
        if (actor == -1) {
            return 0;
        }
        return 3;
    case 0x28:
        return 0;
    case 0x26:
        return 0;
    default:
        return 3;
    }
}

extern "C" s32 DispatchRoomCharacterEvent(RoomCharacter* self, const PlacementEvent& event) {
    s32 result = HandleActorEvent(self, event, self->model->id);
    if (result == 3) {
        if (event.kind == 0x1F) {
#ifdef AWL_HOST
            const RoomActorPlacement& placement = *reinterpret_cast<const RoomActorPlacement*>(event.data);
            SetActorLocation(*self, placement.map, &placement.position);
            self->direction = placement.heading;
            const s32 id = self->model->id;
            gSaveGame->rooms[id] = placement.map;
            gSaveGame->positions[id] = placement.position;
            gSaveGame->directions[id] = placement.heading;
#else
            CharacterLocations* save = gSaveGame;
            const RoomPlacement& placement = *event.placement;
            s32 map = placement.map;
            Vec position, heading;
            CopyVector(&position, &placement.position);
            CopyVector(&heading, &placement.heading);
            SetActorLocation(reinterpret_cast<u8*>(self) + 0x30, map, &position);
            CopyVector(&self->heading, &heading);
            s32 id = self->model->id;
            save->maps[id] = map;
            save->positions[id].x = position.x;
            save->positions[id].y = position.y;
            save->positions[id].z = position.z;
            id = self->model->id;
            save->headings[id].x = heading.x;
            save->headings[id].y = heading.y;
            save->headings[id].z = heading.z;
#endif
            return 0;
        }
#ifdef AWL_HOST
        FieldStateEvent input(event);
        return (self->*roomStates8040E9F8Table[self->state].handlers[3])(&input);
#else
        return (self->*lbl_3_data_795C[self->state].interact)(event);
#endif
    }
    return result;
}
