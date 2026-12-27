#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/FrameEvents.h"
#include "game/Random.h"
#ifdef AWL_HOST
#include "game/FieldEvent.h"
#include "game/ResidentChild.h"
#endif

extern "C" {
extern void* gDialogTask;
extern u32 lbl_80346E00, lbl_80346E04;
extern const s32 lbl_8024F344[2][3];
bool IsResidentActivityScoreLow(Resident*);
#ifdef AWL_HOST
#include "game/DialoguePrompt.h"
#else
void TryOpenDialogueWindow(void*, s32, s32, s32, s32, s32, s32, s32);
#endif

static inline void* Manager() {
    return gDialogTask;
}

#ifdef AWL_HOST
s32 HandleChildTurnToPlayerEvent(ChildTurnAction* self, const FieldStateEvent& event) {
    if (!self->entry.resume && event.kind == 28) {
        void* manager = Manager();
        self->prompted = true;
        gClock->running = false;
        s32 group = IsResidentActivityScoreLow(self->resident) ? 1 : 0;
#else
s32 HandleChildTurnToPlayerEvent(void* self, const void* event) {
    if (!Field<u8>(self, 0xC) && Field<s32>(event, 4) == 28) {
        void* manager = Manager();
        Field<u8>(self, 0x40) = 1;
        gClock->running = false;
        s32 group = IsResidentActivityScoreLow(Field<Resident*>(self, 8)) ? 1 : 0;
#endif
        u32 low = lbl_80346E00;
        u32 index = low + NextRandom() % (lbl_80346E04 - low + 1);
        TryOpenDialogueWindow(manager, 0, 0x30, lbl_8024F344[group][index], -1, 0x70, 0, 0);
        return 0;
    }
    return 3;
}
}

#ifdef AWL_HOST
extern "C" s32 CheckChildInteractionDialoguePriority(void*, u32);

extern "C" s32 UpdateChildWaitForPlayer(ChildWaitAction* self, u32 flags) {
    if (CheckChildInteractionDialoguePriority(self, flags)) return 1;
    if (self->elapsed < 301) ++self->elapsed;
    return 0;
}
#else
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

    explicit ActionArgs(const ActionEntryData& data) : type(9) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
}

static inline bool ChangeAction(void* self, u32 flags) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
        return true;
    }
    return false;
}

extern "C" s32 UpdateChildWaitForPlayer(void* self, u32 flags) {
    if (!ChangeAction(self, flags)) {
        u16& elapsed = Field<u16>(self, 0x20);
        ++elapsed;
        if (elapsed > 301) {
            elapsed = 301;
        }
        return 0;
    }
    return 1;
}
#endif
