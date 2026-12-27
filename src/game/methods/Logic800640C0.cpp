#include "game/RoomActors.h"
#include "game/Virtual.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/ResidentBehavior.h"
#endif

extern "C" {
#ifndef AWL_HOST
Polymorphic<4>* GetResidentMainAction(Resident*);
Polymorphic<4>* GetResidentPriorityAction(Resident*);
Polymorphic<4>* GetResidentSecondaryAction(Resident*);
#endif
void SetResidentModelVariant(Resident*, s32);
void SetResidentMotionState(Resident*, s32);
}

struct Class_802A9B48 {
    s32 type;

    virtual ~Class_802A9B48();
    virtual bool Handle(u32 flags);
    virtual bool Change(u32 flags);
    virtual bool Interrupt(u32 flags);
    virtual s32 Event(void* event);

    Resident* resident;
};

inline Class_802A9B48::~Class_802A9B48() {
#ifdef AWL_HOST
    GetResidentMainAction(resident)->~ResidentAction();
    GetResidentSecondaryAction(resident)->~ResidentAction();
    GetResidentPriorityAction(resident)->~ResidentAction();
#else
    GetResidentMainAction(resident)->~Polymorphic();
    GetResidentSecondaryAction(resident)->~Polymorphic();
    GetResidentPriorityAction(resident)->~Polymorphic();
#endif
}

struct Class_802A9AFC : Class_802A9B48 {
    virtual ~Class_802A9AFC();
    bool restore;
    s32 saved;
};

Class_802A9AFC::~Class_802A9AFC() {
    if (restore) {
        SetResidentModelVariant(resident, saved);
    }
    switch (resident->id) {
    case 14:
    case 17:
    case 22:
    case 23:
        if (resident->state != 0) {
            SetResidentMotionState(resident, 0);
        }
        break;
    }
}

extern "C" {
u8 RegisterResidentLateUpdate(void*);
u8 HandleActiveResidentAction(void*, s32);

u8 UpdateResidentMode(void* self, s32 arg) {
#ifdef AWL_HOST
    if (RegisterResidentLateUpdate(static_cast<ResidentMode*>(self)->resident)) {
#else
    if (RegisterResidentLateUpdate(Field<void*>(self, 8))) {
#endif
        return 1;
    }
    return HandleActiveResidentAction(self, arg);
}

#ifdef AWL_HOST
u8 TryStartResidentSleep(Resident*, u32);
#else
u8 TryStartResidentSleep(void*);
#endif
u8 TryChangeActiveResidentAction(void*, s32);

u8 TryChangeResidentMode(void* self, s32 arg) {
#ifdef AWL_HOST
    if (TryStartResidentSleep(static_cast<ResidentMode*>(self)->resident, arg)) {
#else
    if (TryStartResidentSleep(Field<void*>(self, 8))) {
#endif
        return 1;
    }
    return TryChangeActiveResidentAction(self, arg);
}

u8 CheckResidentInterruptOverride(void*);
u8 TryInterruptActiveResidentAction(void*, s32);

u8 TryInterruptResidentMode(void* self, s32 arg) {
#ifdef AWL_HOST
    if (CheckResidentInterruptOverride(static_cast<ResidentMode*>(self)->resident)) {
#else
    if (CheckResidentInterruptOverride(Field<void*>(self, 8))) {
#endif
        return 1;
    }
    return TryInterruptActiveResidentAction(self, arg);
}
}
