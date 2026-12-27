#include "dolphin/types.h"

struct ActionData {
    s32 kind;
    s32 values[3];
};

struct ResidentAction {
    s32 type;
    virtual ~ResidentAction();
    u8* resident;
};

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
void* ReplaceResidentAction(s32, void*, void*, void*);
extern const ActionEntryData emptyResidentActionEvent;
extern const ActionData defaultResidentActionData;
}

static inline bool ChangeAction(ResidentAction* self, u32 flags) {
    ActionEntryData value = emptyResidentActionEvent;
    value.entry.flag = 0;
    value.entry.data = defaultResidentActionData;
    ActionArgs args(value);
    if (flags & 0x800) {
        u8* resident = self->resident;
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
        return true;
    }
    return false;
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
    if (flags & 0x800) {
        u8* resident = self->resident;
        ReplaceResidentAction(16, resident + 0x2B8, resident, &args);
    }
    return true;
}

extern "C" {
ActionEntryData MakeResidentActionEntry(u8, const ActionData&);
bool TryStartResidentActionOverride(ResidentAction*, u32, const ActionArgs&);

bool ChangeDefaultResidentAction(ResidentAction* self, u32 flags) {
    ActionArgs args(MakeResidentActionEntry(0, defaultResidentActionData));
    return TryStartResidentActionOverride(self, flags, args);
}
}
