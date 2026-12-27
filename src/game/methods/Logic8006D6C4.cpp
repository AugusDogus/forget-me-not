#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/FrameEvents.h"
#include "game/Directions.h"

#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentChild.h"
extern "C" {
bool IsDialogueWindowActive();
bool IsResidentMotionFinishedOrHeld(Resident*);

s32 TryFinishChildTurnDialogue(ChildTurnAction* self) {
    if (self->entry.resume || !self->prompted || !IsResidentMotionFinishedOrHeld(self->resident) ||
        self->turn.step != 0.0f || IsDialogueWindowActive()) return 0;
    gClock->running = true;
    NotifyFieldChange(self->resident);
    self->entry.Start(self->resident, 19);
    return 1;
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

    explicit ActionArgs(const ActionEntryData& data) : type(6) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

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
void* ReplaceResidentAction(s32, void*, void*, void*);
extern void* gDialogTask;
bool IsResidentMotionFinishedOrHeld(Resident*);
s32 SendActorMessage(const ChangeEvent&);

static inline ActionEntryData MakeEntry(void* self) {
    return Field<ActionEntryData>(self, 0xC);
}

s32 TryFinishChildTurnDialogue(void* self) {
    if (!Field<u8>(self, 0xC) && Field<u8>(self, 0x40)) {
        void* manager = gDialogTask;
        if (IsResidentMotionFinishedOrHeld(Field<Resident*>(self, 8)) && Field<f32>(self, 0x3C) == 0.0f &&
            Field<s32>(manager, 0x48) == 0) {
            gClock->running = true;
            void* source = Field<void*>(Field<Resident*>(self, 8), 0x14);
            SendActorMessage(ChangeEvent(Field<s32>(source, 4), 28, 1));
            ActionArgs args(MakeEntry(self));
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(19, resident + 0x2D8, resident, &args);
            return 1;
        }
    }
    return 0;
}
}
#endif
