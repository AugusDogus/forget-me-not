#include "dolphin/types.h"
#include "game/ResidentAction.h"
#include "dolphin/mtx.h"
#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentSequence.h"
#else
struct Class_802A00C8 {
    virtual ~Class_802A00C8() {}
};

struct Class_802A97C0 : ResidentAction {
    virtual ~Class_802A97C0();
    bool Handle(u32 flags);
    bool Change(u32 flags);
    void Query(void* result);
    Class_802A00C8 object;
};

#endif
Class_802A97C0::~Class_802A97C0() {}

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
const Vec* UpdateTurnDirection(void*);
void SetResidentHeading(void*, const Vec*);
void UpdateResidentActionEffects(void*, s32, s32);
}

#ifdef AWL_HOST
extern "C" bool HandleResidentSequenceExitOverride(ResidentAction*, u32);

extern "C" bool UpdateResidentSequenceTurn(ResidentSequenceTurn* self, u32 flags) {
    if (HandleResidentSequenceExitOverride(self, flags)) return true;
    UpdateResidentActionEffects(self->resident, flags, -1);
    SetResidentHeading(self->resident, UpdateTurnDirection(&self->turn));
    return false;
}
#else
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

extern "C" s32 UpdateResidentSequenceTurn(void* self, u32 flags) {
    if (!ChangeAction(self, flags)) {
        UpdateResidentActionEffects(Field<void*>(self, 8), flags, -1);
        SetResidentHeading(Field<void*>(self, 8), UpdateTurnDirection(&Field<u8>(self, 0xC)));
        return 0;
    }
    return 1;
}
#endif
