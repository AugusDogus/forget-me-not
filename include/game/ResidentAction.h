#ifndef GAME_RESIDENT_ACTION_H
#define GAME_RESIDENT_ACTION_H

#include "dolphin/types.h"

struct Resident;

struct ResidentAction {
    ResidentAction(s32 kind, Resident* actor) : type(kind), resident(actor) {}

    s32 type;

    virtual ~ResidentAction();
    virtual bool Finished();
    virtual bool Handle(u32 flags);
    virtual bool Change(u32 flags);
    virtual bool Interrupt(u32 flags);
    virtual bool Advance(bool option);
    virtual void Update();
    virtual s32 Event(void* event);
    virtual bool Test();
    virtual bool Ready();
    virtual bool Busy();
    virtual void Query(void* result) = 0;

    Resident* resident;
};

#ifndef AWL_HOST
inline ResidentAction::~ResidentAction() {}
#endif

#endif
