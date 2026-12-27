#include "game/Field.h"
#include "game/Virtual.h"

struct ResidentActor;

struct ResidentTask : VirtualSlots<4, 0xC> {
    virtual s32 BeginUpdate(u32 events) = 0;
    virtual s32 Tick(u32 events) = 0;
    virtual s32 EndUpdate(u32 events) = 0;
    virtual s32 Handle(void* event) = 0;
};

extern "C" {
s32 TickResidentActor(ResidentActor* actor, u32 events) {
    return Field<ResidentTask>(actor, 0x178).Tick(events);
}

s32 BeginResidentActorUpdate(ResidentActor* actor, u32 events) {
    return Field<ResidentTask>(actor, 0x178).BeginUpdate(events);
}

s32 EndResidentActorUpdate(ResidentActor* actor, u32 events) {
    return Field<ResidentTask>(actor, 0x178).EndUpdate(events);
}

s32 HandleResidentActorEvent(ResidentActor* actor, void* event) {
    return Field<ResidentTask>(actor, 0x178).Handle(event);
}
}
