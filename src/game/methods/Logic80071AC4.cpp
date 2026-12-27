#include "game/Field.h"
#include "game/RoomActors.h"

#ifndef AWL_HOST
void* operator new(unsigned long, void*);

struct ActionArgs {
    s32 type;
    u32 data[5];

    ActionArgs() : type(0) {}
};

extern "C" void* ReplaceResidentAction(s32, void*, Resident*, const ActionArgs&);

struct ResidentAction {
    s32 type;
    virtual ~ResidentAction();
    Resident* resident;

    ResidentAction(s32 type, Resident* resident) : type(type), resident(resident) {}
};

struct EmptyAction : ResidentAction {
    virtual ~EmptyAction();

    explicit EmptyAction(Resident* resident) : ResidentAction(0, resident) {}
};

static inline void ResetAction(Resident* actor, s32 offset) {
    new (&Field<u8>(actor, offset)) EmptyAction(actor);
}

struct ResidentBehavior {
    s32 type;
    virtual ~ResidentBehavior();
    Resident* resident;

    ResidentBehavior(s32 type, Resident* actor) : type(type), resident(actor) {
        ResetAction(resident, 0x1B8);
        ResetAction(resident, 0x2D8);
        ResetAction(resident, 0x2B8);
    }
};

struct IdleBehavior : ResidentBehavior {
    virtual ~IdleBehavior();

    explicit IdleBehavior(Resident* actor) : ResidentBehavior(0, actor) {
        ReplaceResidentAction(0, &Field<u8>(resident, 0x1B8), resident, ActionArgs());
    }
};

extern "C" IdleBehavior* ConstructIdleResidentMode(void* storage, Resident* actor) {
    return new (storage) IdleBehavior(actor);
}
#endif
