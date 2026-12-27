#include "game/Field.h"
#include "game/Virtual.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentTask.h"

struct ItemMessage : FieldEvent {};

extern "C" {
s32 DrawResidentActor(Resident*);
void QueryResidentActorTarget(Resident*, TargetId*);
}

s32 Resident::BeginUpdate(u32 events) { return GetResidentTask(this)->Update(events); }
s32 Resident::Tick(u32 events) { return GetResidentTask(this)->Finish(events); }
s32 Resident::EndUpdate(u32 events) { return GetResidentTask(this)->Interrupt(events); }
s32 Resident::Receive(ItemMessage* event) {
    FieldStateEvent input(*event);
    return GetResidentTask(this)->Event(&input);
}
s32 Resident::Draw(u32) { return DrawResidentActor(this); }
void Resident::GetTarget(TargetId* result) { QueryResidentActorTarget(this, result); }
#else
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
#endif
