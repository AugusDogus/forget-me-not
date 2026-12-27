#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Location.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#else
struct Class_802A9810 {
    Class_802A9810(const Class_802A9810&);

    virtual ~Class_802A9810() {}

    s32 type;
    bool reverse;
    Vec point;
    s32 Location() const;
    Vec Position() const;
};

struct Class_802C4620 {
    Class_802C4620(const Class_802C4620&);
    virtual ~Class_802C4620();
    u8 data[8];
    s32 type;
    u8 details[12];
    Class_802A9810 Destination() const;
    s32 Action(u32 index) const;
};

struct Class_802A9B30 {
    Class_802A9B30(const Class_802A9B30&);

    virtual ~Class_802A9B30() {}

    const void* record;
    u32 index;
    Class_802C4620 At(u32 index) const;
};

struct Class_802A9B18 {
    explicit Class_802A9B18(s32 id);

    virtual ~Class_802A9B18() {}

    const void* records;
    bool Empty() const;
    Class_802A9B30 At(u32 index) const;
};

extern "C" ResidentSave* GetResidentSave(Resident*);

#endif
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionTarget {
    s16 id;
    u8 flags;
    ActionData data;
};

union ActionTargetData {
    ActionTarget target;
    u32 words[5];
};

struct RoomAction {
    u8 flags;
    s32 id;
    s32 target;
    s32 location;
};

union RoomActionData {
    RoomAction action;
    u32 words[4];
};

struct ActionArgs {
    s32 type;

    union {
        ActionTarget target;
        RoomAction room;
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }

    explicit ActionArgs(const RoomActionData& data) : type(2) {
        RoomActionData local = data;
        room = local.action;
    }
};

enum ResidentActorId { NoActor = -1, LastActor = 64 };

extern "C" {
extern const ActionTargetData emptyResidentActionTarget;
extern const RoomActionData emptyResidentRoomAction;
extern const ActionData defaultResidentActionData;
extern const u8 residentScheduledTargetFlag;
extern const u8 residentScheduledRouteFlag;
extern const u8 residentPresetRouteFlag;
extern void* gEventManager;
void* ReplaceResidentAction(s32, void*, void*, const ActionArgs&);
s32 FindResidentInteractionTarget(Resident*);
bool CheckResidentActivityCondition(s32, s32, s32, s32);
bool TryStartMatchingEvent(void*, s32, s32, s32);
}

static inline ActionTargetData MakeTarget(s32 id) {
    ActionTargetData data = emptyResidentActionTarget;
    data.target.id = id;
    u32 bits = 0;
    bits |= residentScheduledTargetFlag;
    data.target.flags = bits;
    data.target.data = defaultResidentActionData;
    return data;
}

static inline RoomActionData MakeRoomAction(s32 action, s32 location, bool special) {
    RoomActionData data = emptyResidentRoomAction;
    u32 flags = 0;
    flags |= residentScheduledRouteFlag;
    if (special) {
        flags |= residentPresetRouteFlag;
    }
    data.action.flags = flags;
    data.action.id = action;
    data.action.target = -1;
    data.action.location = location;
    return data;
}

#ifdef AWL_HOST
extern "C" bool DispatchResidentActionSequenceStep(ResidentSequenceSelect* self, u32 flags) {
    Resident* actor = self->resident;
    ResidentSave* save = GetResidentSave(actor);
    if (flags & 0x600) self->state = -1;
    if (self->state != -1) {
        TryStartMatchingEvent(gEventManager, self->state, actor->id, save->location);
        self->state = -1;
        return false;
    }

    const ResidentSequence step(actor);
    if (!step.command) return true;
    switch (step.command->kind) {
    case ResidentMotion::MoveCommand:
        ReplaceResidentAction(11, actor->mainStorage, actor, ActionArgs());
        break;
    case ResidentMotion::BranchCommand: {
        const s32 selected = FindResidentInteractionTarget(actor);
        ReplaceResidentAction(6, actor->mainStorage, actor, ActionArgs(MakeTarget(selected)));
        break;
    }
    case ResidentMotion::TargetCommand: {
        const ResidentMotion::Target& target = step.schedule.targets[step.command->index];
        s32 location = save->location;
        if (target.facing == ResidentMotion::TowardLocation && LocationAvailable(target.location))
            location = target.location;
        const s32 action = target.variant == ResidentMotion::NoVariant ? -1 : target.variant;
        const bool special = save->location == 0xA6 &&
            CheckResidentActivityCondition(18, actor->id, action, -1);
        RoomActionData data = MakeRoomAction(action, location, special);
        ReplaceResidentAction(2, actor->mainStorage, actor, ActionArgs(data));
        break;
    }
    }
    return true;
}
#else
extern "C" s32 DispatchResidentActionSequenceStep(void* self, u32 flags) {
    s32& state = Field<s32>(self, 0x10);
    if (flags & 0x600) {
        state = -1;
    }
    if (state == -1) {
        s32 id = Field<Resident*>(self, 8)->id;
        Class_802A9B18 choices(id);
        if (!choices.Empty()) {
            ResidentSave* save = GetResidentSave(Field<Resident*>(self, 8));
            Class_802C4620 entry(choices.At(Field<u8>(save, 0x26)).At(Field<u8>(save, 0x27)));
            switch (entry.type) {
            case 1: {
                ReplaceResidentAction(11, Field<u8*>(self, 8) + 0x1B8, Field<Resident*>(self, 8),
                            ActionArgs());
                break;
            }
            case 2: {
                s32 selected = FindResidentInteractionTarget(Field<Resident*>(self, 8));
                u8* storage = Field<u8*>(self, 8) + 0x1B8;
                ReplaceResidentAction(6, storage, Field<Resident*>(self, 8),
                            ActionArgs(MakeTarget(selected)));
                break;
            }
            case 3: {
                Class_802A9810 destination(entry.Destination());
                s32 location = save->location;
                if (destination.type == 2) {
                    s32 next = destination.Location();
                    if (LocationAvailable(next)) {
                        location = next;
                    }
                }
                s32 action = entry.Action(0);
                bool special = false;
                if (save->location == 0xA6 && CheckResidentActivityCondition(18, id, action, -1)) {
                    special = true;
                }
                u8* storage = Field<u8*>(self, 8) + 0x1B8;
                RoomActionData data = MakeRoomAction(action, location, special);
                ReplaceResidentAction(2, storage, Field<Resident*>(self, 8), ActionArgs(data));
                break;
            }
            }
        }
        return 1;
    }
    if (state != -1) {
        s32 location = GetResidentSave(Field<Resident*>(self, 8))->location;
        ResidentActorId id = static_cast<ResidentActorId>(Field<Resident*>(self, 8)->id);
        TryStartMatchingEvent(gEventManager, state, id, location);
        state = -1;
    }
    return 0;
}
#endif
