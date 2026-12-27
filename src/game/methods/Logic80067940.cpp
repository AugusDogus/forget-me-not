#include "game/Field.h"

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

struct ActionTriple {
    PairData data;
    u8 third;
};

struct ActionArgs {
    s32 type;
    ActionPair pair;
    u8 third;
    u8 remaining[17];

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTriple& data) : type(5) {
        ActionTriple local;
        local.data = data.data;
        local.third = data.third;
        pair = local.data.pair;
        third = local.third;
    }
};

extern "C" {
extern const PairData defaultActionTriplePair;
extern const u8 defaultActionTripleThird;
void* ReplaceResidentAction(s32, void*, void*, void*);
}

#ifdef AWL_HOST
#include "game/ResidentTarget.h"

extern "C" {
void ApplyResidentMotionMode(Resident*, const ResidentPlaybackMode&, s32);

bool FinishResidentTarget(Resident* actor, const ResidentTarget& target, bool script) {
    if (target.flags & 1) {
        ApplyResidentMotionMode(actor, target.motion, 0);
        ActionArgs args;
        ReplaceResidentAction(0, actor->secondaryStorage, actor, &args);
    } else if (target.flags & 2) {
        ActionTriple value = {};
        value.data.pair.second = script;
        ActionArgs args(value);
        ReplaceResidentAction(13, actor->mainStorage, actor, &args);
    } else {
        ActionArgs args;
        ReplaceResidentAction(14, actor->mainStorage, actor, &args);
    }
    return true;
}

bool FinishResidentPlayerScriptAction(ResidentTargetScript* self, u32) {
    return FinishResidentTarget(self->resident, self->target, true);
}
}
#else
struct ActionData {
    s32 kind;
    s32 values[3];
};

extern "C" {
void ApplyResidentMotionMode(void*, const ActionData&, s32);
ActionData CopyResidentMotionMode(const ActionData*);

s32 FinishResidentPlayerScriptAction(void* self) {
    u8 flags = Field<u8>(self, 0xE);
    if (flags & 1) {
        ApplyResidentMotionMode(Field<void*>(self, 8), CopyResidentMotionMode(&Field<ActionData>(self, 0x10)), 0);
        ActionArgs args;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(0, resident + 0x2D8, resident, &args);
    } else if (flags & 2) {
        ActionTriple value;
        value.data = defaultActionTriplePair;
        value.third = defaultActionTripleThird;
        value.data.pair.first = 0;
        value.data.pair.second = 1;
        value.third = 0;
        ActionArgs args(value);
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(13, resident + 0x1B8, resident, &args);
    } else {
        ActionArgs args;
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(14, resident + 0x1B8, resident, &args);
    }
    return 1;
}
}
#endif
