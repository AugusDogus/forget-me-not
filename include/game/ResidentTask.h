#ifndef GAME_RESIDENT_TASK_H
#define GAME_RESIDENT_TASK_H

#include "game/RoomActors.h"

struct ResidentMode;

struct ResidentTask {
    ResidentTask(s32 kind, Resident* actor);
    virtual ~ResidentTask();
    virtual s32 Update(u32 events);
    virtual s32 Finish(u32 events);
    virtual s32 Interrupt(u32 events);
    virtual s32 Event(void* event);

    s32 type;
    Resident* resident;

    ResidentMode& Mode() const;
    s32 ActorId() const { return resident->id; }
    void Start(s32 action);
    void RestoreLocation();
};

extern "C" {
ResidentTask* ConstructResidentTask(u32 type, void* storage, Resident* actor, bool resume);
ResidentTask* ReplaceResidentTask(s32 type, void* storage, Resident* actor);
ResidentTask* GetResidentTask(Resident* actor);
}

#endif
