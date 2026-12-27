#include "game/Field.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"
#include "game/Room.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/ResidentRoomChange.h"
#include "game/Scene.h"

struct ActionArgs {
    s32 type;
    RoomAction room;
    s32 unused;
};

extern "C" void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);

Class_802A9608::Class_802A9608(Resident* actor, const ActionArgs& args)
    : ResidentRoomChange(Exiting, actor, args.room), facing() {
    BeginTurnTowardPoint(&facing, &unitZ, &origin, &unitZ);
    if (state == Refused || !MapChangePoint(action.target).Check(actor->id, NULL, NULL)) {
        state = Refused;
    } else if (actor->room != gSceneController->currentMode) {
        state = Complete;
    } else {
        Vec target;
        if (action.target == 13 || action.target == 81) {
            PSVECScale(&axisSouth, &target, 2.0f);
            time.AddSeconds(90);
        } else {
            const MapChangePoint other(MapChangePoint(action.target).record->link);
            PSVECScale(&other.record->direction, &target, -2.0f);
        }
        PSVECAdd(&actor->position, &target, &target);
        BeginTurnTowardPoint(&facing, &target, &actor->position, &actor->direction);
    }
    PlayResidentStateMotion(actor, 0, 0);
}
#else
extern "C" {
struct ActiveRoom {
    u8 data[0x68];
    s32 room;
};

extern ActiveRoom* gSceneController;
void PlayResidentStateMotion(Resident*, s32, s32);
void BeginTurnTowardPoint(void*, const Vec*, const Vec*, const Vec*);
}

struct Class_802A9AC4 {
    s32 type;

    virtual ~Class_802A9AC4() {}

    Resident* resident;

    Class_802A9AC4(s32 kind, Resident* actor) : type(kind), resident(actor) {}
};

struct Class_802C11A8 {
    Class_802C11A8();
    virtual ~Class_802C11A8();
    u8 data[0x84];
    void Reset();
};

struct Class_802A00C8 {
    virtual ~Class_802A00C8() {}

    Vec start;
    Vec end;
    f32 distance;

    Class_802A00C8() : start(unitZ), end(unitZ), distance(0.0f) {
        BeginTurnTowardPoint(this, &unitZ, &origin, &unitZ);
    }
};

struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

struct ActionArgs {
    s32 type;
    RoomAction room;
    s32 unused;
};

struct Class_802A9608 : Class_802A9AC4 {
    virtual ~Class_802A9608();
    RoomAction action;
    bool allowed;
    s32 state;
    GameTime time;
    Class_802C11A8 search;
    Class_802A00C8 path;
    Class_802A9608(Resident* actor, const ActionArgs& args);
};

Class_802A9608::Class_802A9608(Resident* actor, const ActionArgs& args)
    : Class_802A9AC4(4, actor), action(args.room), allowed(true), state(0), time(*gClock) {
    search.Reset();
    MapChangePoint point(action.target);
    if (point.Check(resident->id, NULL, NULL)) {
        if (Field<s32>(resident, 0x64) == gSceneController->room) {
            Vec target = axisSouth;
            state = 0;
            switch (action.target) {
            case 13:
            case 81: {
                Vec position = Field<Vec>(resident, 0x4C);
                Vec direction = axisSouth;
                PSVECScale(&direction, &direction, 2.0f);
                PSVECAdd(&position, &direction, &target);
                time.AddSeconds(90);
                break;
            }
            default: {
                const MapChangePoint& current = MapChangePoint(action.target);
                MapChangePoint other(current.record->link);
                Vec position = Field<Vec>(resident, 0x4C);
                Vec direction = other.record->direction;
                PSVECScale(&direction, &direction, -2.0f);
                PSVECAdd(&position, &direction, &target);
                break;
            }
            }
            BeginTurnTowardPoint(&path, &target, &Field<Vec>(resident, 0x4C), &Field<Vec>(resident, 0x58));
        } else {
            state = 4;
        }
    } else {
        state = 4;
        allowed = false;
    }
    PlayResidentStateMotion(resident, 0, 0);
}
#endif
