#ifndef GAME_RESIDENT_ROOM_CHANGE_H
#define GAME_RESIDENT_ROOM_CHANGE_H

#include "game/ResidentRoute.h"
#include "game/FrameEvents.h"
#include "game/Room.h"

// Both sides of a doorway use the same delay, walking path and interaction messages.
struct ResidentRoomChange : ResidentAction {
    enum Side { Exiting = 4, Entering = 5 };
    enum Phase { Opening, Waiting, Walking, Closing, Complete, Ascending, Descending, Refused };

    ResidentRoomChange(Side side, Resident* actor, const RoomAction& room)
        : ResidentAction(side, actor), action(room), state(Refused), time(*gClock), points() {
        ResetWaypointPath(&path);
        const u32 count = sizeof(mapChangeRecords) / sizeof(mapChangeRecords[0]);
        if (static_cast<u32>(action.target) < count) {
            const MapChangeRecord& point = mapChangeRecords[action.target];
            if (point.room >= 0 && static_cast<u32>(point.link) < count) state = Opening;
        }
    }
    virtual ~ResidentRoomChange();
    virtual bool Handle(u32 flags) = 0;
    virtual bool Change(u32 flags) = 0;
    virtual bool Interrupt(u32 flags) = 0;
    virtual void Update() = 0;

    RoomAction action;
    Phase state;
    GameTime time;
    WaypointPath path;
    Vec points[3];

    s32 Send(s32 kind) const;
    void CloseDoor() const;
    bool ProcessDoorEvents(u32 flags);
    bool BeginFrame(u32 flags);
    void StartWalk();
    void StepMovement();
    void StartClimb();
    void Restart();
    bool TryFinish(u32 flags);
};

struct Class_802A9608 : ResidentRoomChange {
    Class_802A9608(Resident*, const ActionArgs&);
    virtual ~Class_802A9608();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Update();
    void Query(void* result);

    struct {
        u32 field00;
        Vec target, direction;
        f32 step;
    } facing;
};

struct Class_802A95D0 : ResidentRoomChange {
    Class_802A95D0(Resident*, const ActionArgs&);
    virtual ~Class_802A95D0();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    void Update();
    void Query(void* result);
};

typedef Class_802A9608 ResidentRoomExit;
typedef Class_802A95D0 ResidentRoomEntry;
typedef char ResidentExitFitsActionSlot[
    sizeof(ResidentRoomExit) <= sizeof(((Resident*)0)->mainStorage) ? 1 : -1];
typedef char ResidentEntryFitsActionSlot[
    sizeof(ResidentRoomEntry) <= sizeof(((Resident*)0)->mainStorage) ? 1 : -1];

extern "C" {
void SetResidentPosition(Resident*, const Vec&, bool);
void SetResidentHeading(Resident*, const Vec&);
void PlayResidentStateMotion(Resident*, s32, s32);
}

#endif
