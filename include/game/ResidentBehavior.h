#ifndef GAME_RESIDENT_BEHAVIOR_H
#define GAME_RESIDENT_BEHAVIOR_H

#include "game/ResidentAction.h"
#include "game/ResidentTask.h"

struct ResidentMode {
    ResidentMode(s32 kind, Resident* actor);
    virtual ~ResidentMode();
    virtual bool Handle(u32 events);
    virtual bool Change(u32 events);
    virtual bool Interrupt(u32 events);
    virtual s32 Event(void* event);

    s32 type;
    Resident* resident;

    const Vec* Position() const { return &resident->position; }
    s32 Room() const { return resident->room; }
    void Start(s32 action);
};

extern "C" {
ResidentMode* GetResidentBehavior(Resident* actor);
ResidentAction* GetResidentMainAction(Resident* actor);
ResidentAction* GetResidentPriorityAction(Resident* actor);
ResidentAction* GetResidentSecondaryAction(Resident* actor);
ResidentAction* GetActiveResidentAction(ResidentMode* mode);
}

#endif
