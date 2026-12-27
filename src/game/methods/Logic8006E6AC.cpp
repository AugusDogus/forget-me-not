#include "game/Field.h"
#include "game/ResidentAction.h"
#include "game/RoomActors.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"
#include "game/Task.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentChild.h"
#endif

struct ActionOption {
    s32 fields[8];
};

extern "C" {
extern const ActionOption lbl_8024F35C[3];
extern void* gDialogTask;
bool IsResidentMotionFinishedOrHeld(Resident*);
#ifdef AWL_HOST
bool IsDialogueWindowActive();
void ShowChildActionReaction(HeldChildReaction*, s32, const ActionOption*);

s32 UpdateHeldChildReaction(HeldChildReaction* self) {
    if (self->state == 1 && IsResidentMotionFinishedOrHeld(self->resident)) {
        s32 index = self->option == 2 ? 0 : self->option == 1 ? 1 : 2;
        ShowChildActionReaction(self, roomActors->xButtonCount, &lbl_8024F35C[index]);
    } else if (self->state == 2 && !IsDialogueWindowActive()) {
        gClock->running = true;
        self->state = 3;
    }
    return 0;
}
#else
s32 GetHeldChildXButtonCount(Resident*);
void ShowChildActionReaction(void*, s32, const ActionOption*);

s32 UpdateHeldChildReaction(void* self) {
    s32 state = Field<s32>(self, 0x10);
    if (state == 1) {
        if (IsResidentMotionFinishedOrHeld(Field<Resident*>(self, 8))) {
            s32 type = Field<s32>(self, 0xC);
            s32 index = type != 2 ? (type != 1 ? 2 : 1) : 0;
            ShowChildActionReaction(self, GetHeldChildXButtonCount(Field<Resident*>(self, 8)), &lbl_8024F35C[index]);
        }
    } else if (state == 2 && Field<s32>(gDialogTask, 0x48) == 0) {
        gClock->running = true;
        Field<s32>(self, 0x10) = 3;
    }
    return 0;
}
#endif
}

struct Class_802A8E0C {
    explicit Class_802A8E0C(s32 id);

    virtual ~Class_802A8E0C() {}

    u32 Value() const;
    s32 id;
    const void* entry;
};

#ifdef AWL_HOST
typedef Resident ActionResident;
#else
struct ActionResident : Resident {
    u8 field154[0x358 - sizeof(Resident)];
    Vec points[32];
};
#endif

static inline u32 Roll(const u32& low, const u32& high) {
    return low + NextRandom() % (high - low + 1);
}

extern "C" {
extern u32 lbl_80346E18, lbl_80346E1C;
extern u32 lbl_80346E20, lbl_80346E24;
extern u32 lbl_80346E28, lbl_80346E2C;
extern u32 lbl_80346E30, lbl_80346E34;
extern u32 lbl_80346E38, lbl_80346E3C;
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif
extern const s8 lbl_8034A53C[4];
extern void* gIconManager;
ResidentSave* GetResidentSave(Resident*);
Vec GetResidentModelPosition(Resident*);
void CreateCurrentRoomObjectIcon(void*, s32, const Vec*, s32, f32, f32);

#ifdef AWL_HOST
void ShowChildActionReaction(HeldChildReaction* self, s32 actionCount, const ActionOption* options) {
#else
void ShowChildActionReaction(void* self, s32 actionCount, const ActionOption* options) {
#endif
    u32 count = actionCount;
    s32 variation;
    Vec* position;
    s32 affinity;
    s32 chance;
    s32 group;
    u32 effectMin;
    u32 triggerMin;

    if (count > 1) {
        if (count > 2) {
            effectMin = lbl_80346E18;
            variation = count * 90 / 4 + 22 < Roll(effectMin, lbl_80346E1C) ? -1 : 0;
        } else {
            variation = 1;
        }
    } else {
        variation = 2;
    }

#ifdef AWL_HOST
    ActionResident* actor = self->resident;
    position = actor->waypoints;
#else
    ActionResident* actor = Field<ActionResident*>(self, 8);
    position = &actor->points[0];
#endif
    *position = GetResidentModelPosition(actor);
    CreateCurrentRoomObjectIcon(gIconManager, lbl_8034A53C[variation + 1], position, 1, 0.5f, 1.0f);

    if (count >= 5) {
        triggerMin = lbl_80346E20;
        if (static_cast<s32>(Roll(triggerMin, lbl_80346E24)) <= 70) {
#ifdef AWL_HOST
            affinity = GetResidentSave(actor)->mood;
#else
            affinity = Field<u8>(GetResidentSave(Field<ActionResident*>(self, 8)), 7);
#endif
            chance = static_cast<s32>(Class_802A8E0C(1).Value()) * 90 / 100 + 10;
            const u32 groupMin = lbl_80346E30;
            group = chance < static_cast<s32>(Roll(groupMin, lbl_80346E34)) ? 1 : 0;
            s32 block = static_cast<s32>(Roll(lbl_80346E28, lbl_80346E2C)) <= affinity ? 1 : 0;
            s32 index = block * 4 + group * 2 + Roll(lbl_80346E38, lbl_80346E3C);
            void* manager = gDialogTask;
            gClock->running = false;
            TryOpenDialogueWindow(manager, 0, 48, options->fields[index], -1, 112, 0, 0);
#ifdef AWL_HOST
            self->state = 2;
#else
            Field<s32>(self, 0x10) = 2;
#endif
            return;
        }
    }
#ifdef AWL_HOST
    self->state = 3;
#else
    Field<s32>(self, 0x10) = 3;
#endif
}
}

#ifdef AWL_HOST
extern "C" s32 SignalHeldChildReactionComplete(HeldChildReaction* self) {
    if (self->state == 3) {
        NotifyFieldChange(self->resident);
        self->state = 4;
    }
    return 0;
}
#else
struct ChangeEvent {
    s32 sender;
    s32 type;
    s32 command;
    s32 state;
    s32 actor;
    s32 target;
    s32 index;
    s32 object;
    Vec position;
    f32 angle;

    ChangeEvent(s32 source, s32 kind, s32 id)
        : sender(source), type(kind), command(0), state(0), actor(id), target(-1), index(-1),
          object(0), position(origin), angle(0.0f) {}

    virtual ~ChangeEvent() {}
};

extern "C" {
s32 SendActorMessage(const ChangeEvent&);

s32 SignalHeldChildReactionComplete(void* self) {
    if (Field<s32>(self, 0x10) == 3) {
        void* source = Field<void*>(Field<Resident*>(self, 8), 0x14);
        SendActorMessage(ChangeEvent(Field<s32>(source, 4), 28, 1));
        Field<s32>(self, 0x10) = 4;
    }
    return 0;
}
}
#endif

struct Class_802A9410 : ResidentAction {
    virtual ~Class_802A9410();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    bool Interrupt(u32 flags);
    s32 Event(void* event);
    void Query(void* result);
};

Class_802A9410::~Class_802A9410() {
#ifdef AWL_HOST
    resident->flags[1].value = 0;
#else
    Field<PriorityMask>(resident, 0x15C)[1].value = 0;
#endif
}

struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionEntry {
    u8 flag;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;
    ActionEntry entry;

    void Set(const ActionEntryData& data) {
        type = 9;
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
}

extern "C" s32 CheckChildInteractionDialoguePriority(void* self, u32 flags) {
    ActionArgs args;
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    args.Set(value);
    if (flags & 0x800) {
#ifdef AWL_HOST
        Resident* child = static_cast<ResidentAction*>(self)->resident;
        ReplaceResidentAction(16, child->priorityStorage, child, &args);
#else
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
#endif
        return 1;
    }
    return 0;
}
