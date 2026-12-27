#include "dolphin/types.h"

#ifdef AWL_HOST
#include "game/ResidentAction.h"
#include "game/ResidentActor.h"
typedef ResidentPlaybackMode ActionData;
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ResidentAction {
    s32 type;
    virtual ~ResidentAction();
    u8* resident;
};
#endif

struct DataAction : ResidentAction {
    ActionData data;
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
#ifdef AWL_HOST
bool TryStartResidentActionOverride(ResidentAction*, u32, const ActionArgs&);
#else
void* ReplaceResidentAction(s32, void*, void*, void*);
#endif
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
}

static inline bool ChangeAction(ResidentAction* self, u32 flags) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
#ifdef AWL_HOST
    return TryStartResidentActionOverride(self, flags, args);
#else
    if (flags & 0x800) {
        u8* resident = self->resident;
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
        return true;
    }
    return false;
#endif
}

extern "C" bool HandleResidentSequenceExitOverride(ResidentAction* self, u32 flags) {
    return ChangeAction(self, flags);
}

extern "C" bool HandleResidentSequenceSelectionOverride(ResidentAction* self, u32 flags) {
    return ChangeAction(self, flags);
}

extern "C" bool HandleResidentScriptOverride(ResidentAction* self, u32 flags) {
    return ChangeAction(self, flags);
}

static inline ActionEntryData MakeAction(const ActionData& data) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = data;
    return value;
}

extern "C" bool HandleResidentTemporaryMotionOverride(DataAction* self, u32 flags) {
    ActionArgs args(MakeAction(self->data));
#ifdef AWL_HOST
    TryStartResidentActionOverride(self, flags, args);
#else
    if (flags & 0x800) {
        u8* resident = self->resident;
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
    }
#endif
    return true;
}

#ifdef AWL_HOST
extern "C" bool ChangeDefaultResidentAction(ResidentAction* self, u32 flags) {
    return ChangeAction(self, flags);
}
#else
extern "C" {
ActionEntryData MakeResidentActionEntry(u8, const ActionData&);
bool TryStartResidentActionOverride(ResidentAction*, u32, const ActionArgs&);

bool ChangeDefaultResidentAction(ResidentAction* self, u32 flags) {
    ActionArgs args(MakeResidentActionEntry(0, defaultResidentActionData));
    return TryStartResidentActionOverride(self, flags, args);
}
}
#endif
