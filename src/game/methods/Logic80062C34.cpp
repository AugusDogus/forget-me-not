#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Virtual.h"

extern "C" {
ResidentSave* GetResidentSave(Resident*);
#ifdef AWL_HOST
s16 SetResidentLocation(ResidentSave*, s16);
s16 SetPreviousResidentLocation(ResidentSave*, s16);
#else
s16 SetResidentLocation(ResidentSave*, s32);
s16 SetPreviousResidentLocation(ResidentSave*, s32);
#endif
}

#ifdef AWL_HOST
#include "game/ResidentTask.h"
typedef ResidentTask Class_802A90A8;
void ResidentTask::RestoreLocation() {
    ResidentSave* save = GetResidentSave(resident);
    SetResidentLocation(save, save->previousLocation);
    SetPreviousResidentLocation(save, 0);
}
#else
struct Class_802A90A8 {
    s32 type;

    virtual ~Class_802A90A8() {
        Field<Polymorphic<4> >(resident, 0x198).~Polymorphic();
    }
    virtual s32 Update(u32 events);
    virtual s32 Finish(u32 events);
    virtual s32 Interrupt(u32 events);
    virtual s32 Event(void* event);

    Resident* resident;

    void RestoreLocation() {
        ResidentSave* save = GetResidentSave(resident);
        SetResidentLocation(save, Field<s16>(save, 0x2A));
        SetPreviousResidentLocation(save, 0);
    }
};

#endif

struct Class_802A9020 : Class_802A90A8 {
    virtual ~Class_802A9020();
    s32 Update(u32 events);
    s32 Finish(u32 events);
    s32 Event(void* event);
};

Class_802A9020::~Class_802A9020() {}

struct Class_802A9004 : Class_802A90A8 {
    virtual ~Class_802A9004();
    s32 Update(u32 events);
    s32 Finish(u32 events);
    s32 Event(void* event);
};

Class_802A9004::~Class_802A9004() {
    RestoreLocation();
}

struct Class_802A8FE8 : Class_802A90A8 {
    virtual ~Class_802A8FE8();
    s32 Update(u32 events);
    s32 Finish(u32 events);
    s32 Event(void* event);
    u8 data[0xC];
    bool restore;
};

Class_802A8FE8::~Class_802A8FE8() {
    if (restore) {
        RestoreLocation();
    }
}

struct Class_802A8FCC : Class_802A90A8 {
    virtual ~Class_802A8FCC();
    s32 Finish(u32 events);
    s32 Event(void* event);
};

Class_802A8FCC::~Class_802A8FCC() {
    RestoreLocation();
}

struct Class_802A8FB0 : Class_802A90A8 {
    virtual ~Class_802A8FB0();
};

Class_802A8FB0::~Class_802A8FB0() {}

struct Class_802A8F94 : Class_802A90A8 {
    virtual ~Class_802A8F94();
};

Class_802A8F94::~Class_802A8F94() {}
