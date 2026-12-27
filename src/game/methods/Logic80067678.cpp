#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/Task.h"

struct Class_802A9900 {
    Class_802A9900(const Class_802A9900&);

    virtual ~Class_802A9900() {}

    const void* record;
    bool Empty() const;
    u32 Group() const;
};

struct Class_802A98A4 {
    Class_802A98A4(const Class_802A98A4&);

    virtual ~Class_802A98A4() {}

    const void* record;
    bool Empty() const;
    u32 Set() const;
    u32 Select() const;
};

struct Class_802A9898 {
    Class_802A9898(const Class_802A9898&);

    virtual ~Class_802A9898() {}

    const void* record;
    bool Empty() const;
    s32 Action(u32 index) const;
};

struct Class_802A98F4 {
    explicit Class_802A98F4(s32 actor);

    virtual ~Class_802A98F4() {}

    const void* records;
    Class_802A9900 At(u32 index) const;
    Class_802A98A4 Group(u32 index) const;
    Class_802A9898 Set(u32 index) const;
};

struct ActionData {
    s32 kind;
    s32 id;
    f32 amount;
    s32 option;
};

struct ActionArgs {
    s32 type;
    ActionData data;
    s32 unused;

    explicit ActionArgs(const ActionData& source) : type(3) {
        ActionData local = source;
        data.kind = local.kind;
        data.id = local.id;
        data.amount = local.amount;
        data.option = local.option;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
ActionData MakeIndexedResidentMotion(s32, s32);

#ifndef AWL_HOST
bool TryStartWeightedResidentTargetAction(void* self) {
    Class_802A98F4 choices(Field<Resident*>(self, 8)->id);
    Class_802A9900 choice(choices.At(Field<u32>(self, 0x3C)));
    if (!choice.Empty()) {
        Class_802A98A4 group(choices.Group(choice.Group()));
        if (!group.Empty()) {
            Class_802A9898 set(choices.Set(group.Set()));
            if (!set.Empty()) {
                s32 action = set.Action(group.Select());
                if (action >= 0) {
                    ActionArgs args(MakeIndexedResidentMotion(action, 0));
                    u8* resident = Field<u8*>(self, 8);
                    ReplaceResidentAction(17, resident + 0x2B8, resident, &args);
                    return true;
                }
            }
        }
    }
    return false;
}

#endif
void EndResidentLookAt(void*);
}

#ifdef AWL_HOST
#include "game/ResidentTarget.h"
#include "game/EventInterpreter.h"
#include "game/ResidentTargetActions.h"
extern "C" s32 SelectResidentTargetWeight(const ResidentTargetActions::Group*);

extern "C" bool TryStartWeightedResidentTargetAction(ResidentTargetAction* self) {
    Resident* actor = self->resident;
    const ResidentTargetActions::Actions& actions = residentTargetActions[RoomActors::Slot(actor->id)];
    if (self->selected >= actions.ruleCount) return false;
    const s32 groupId = actions.rules[self->selected].group;
    if (groupId < 0 || groupId >= actions.groupCount) return false;
    const ResidentTargetActions::Group& group = actions.groups[groupId];
    if (group.set >= actions.setCount || !actions.sets[group.set]) return false;
    const s32 index = SelectResidentTargetWeight(&group);
    if (index < 0) return false;
    ActionArgs args(MakeIndexedResidentMotion(actions.sets[group.set][index], 0));
    ReplaceResidentAction(17, actor->priorityStorage, actor, &args);
    return true;
}

extern "C" void ActivateEventScript(void*);

Class_802A9860::Class_802A9860(Resident* actor, const ResidentTarget& value)
    : ResidentAction(9, actor), target(value) {
    ActivateEventScript(&gEventManager->script);
}

Class_802A9860::~Class_802A9860() {
    resident->flags[1].value = 0;
    EndResidentLookAt(resident);
}
#else
struct Class_802A9860 : ResidentAction {
    virtual ~Class_802A9860();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
};

Class_802A9860::~Class_802A9860() {
    Field<PriorityMask>(resident, 0x15C)[1].value = 0;
    EndResidentLookAt(resident);
}
#endif
