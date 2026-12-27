#include "game/Field.h"
#include "game/RoomActors.h"

#ifdef AWL_HOST
#include "game/EventInterpreter.h"
#include "game/FieldEvent.h"
#include "game/ResidentChild.h"
extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
void ChangeResidentActivity(Resident*, s32);
bool TryStartMatchingEvent(EventManager*, s32, s32, s32);
bool TryStartEventById(EventManager*, s32, s32, s32);
void PauseScriptTask(ScriptTask*);

s32 HandleChildWaitForPlayerEvent(ChildWaitAction* self, const FieldStateEvent& event) {
    Resident* child = self->resident;
    switch (event.kind) {
    case 6:
        if (event.field00 == 1 && !TryStartMatchingEvent(gEventManager, 2, child->id, 0)) {
            self->state = 1;
            return 0;
        }
        break;
    case 14:
        ChangeResidentActivity(child, 7);
        return 0;
    case 28:
        if (self->state == 1 && TryStartEventById(gEventManager, 403, child->id, 0)) {
            self->state = 0;
            PauseScriptTask(&gEventManager->script);
            ChildWaitArgs empty = {};
            ReplaceResidentAction(0, child->priorityStorage, child, &empty);
            ChildWaitEntry entry = {1, self->elapsed, self->entry.previous};
            entry.Start(child, 18);
            return 1;
        }
        break;
    }
    return 3;
}
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ActionEntry {
    u8 flag;
    u16 id;
    ActionData data;
};

union ActionEntryData {
    ActionEntry entry;
    u32 words[5];
};

struct ActionArgs {
    s32 type;
    ActionEntry entry;

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionEntryData& data) : type(6) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

struct ActionEvent {
    s32 actor;
    s32 type;
};

extern "C" {
extern u8* gEventManager;
extern const ActionEntryData emptyResidentActionEntry;
void* ReplaceResidentAction(s32, void*, void*, void*);
void ChangeResidentActivity(Resident*, s32);
bool TryStartMatchingEvent(void*, s32, s32, s32);
bool TryStartEventById(void*, s32, s32, s32);
void PauseScriptTask(void*);
ActionData CopyResidentMotionMode(const ActionData*);

static inline ActionEntryData MakeEntry(void* self, const ActionData& data) {
    ActionEntryData entry = emptyResidentActionEntry;
    entry.entry.flag = 1;
    entry.entry.id = Field<u16>(self, 0x20);
    entry.entry.data = data;
    return entry;
}

s32 HandleChildWaitForPlayerEvent(void* self, const ActionEvent& event) {
    Resident* actor = Field<Resident*>(self, 8);
    s32 id = actor->id;
    switch (event.type) {
    case 6:
        if (event.actor == 1 && !TryStartMatchingEvent(gEventManager, 2, id, 0)) {
            Field<s32>(self, 0x24) = 1;
            return 0;
        }
        break;
    case 14:
        ChangeResidentActivity(actor, 7);
        return 0;
    case 28:
        if (Field<s32>(self, 0x24) == 1) {
            u8* manager = gEventManager;
            if (TryStartEventById(manager, 403, id, 0)) {
                Field<s32>(self, 0x24) = 0;
                PauseScriptTask(manager + 0x60);
                ActionArgs empty;
                u8* resident = Field<u8*>(self, 8);
                ReplaceResidentAction(0, resident + 0x2B8, resident, &empty);
                const ActionData& data = CopyResidentMotionMode(&Field<ActionData>(self, 0x10));
                const ActionEntryData& entry = MakeEntry(self, data);
                ActionArgs args(entry);
                resident = Field<u8*>(self, 8);
                ReplaceResidentAction(18, resident + 0x2D8, resident, &args);
                return 1;
            }
        }
        break;
    }
    return 3;
}
}
#endif
