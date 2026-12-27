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

extern "C" bool AdvanceResidentTargetAction(ResidentTargetAction* self, bool option) {
    Resident* actor = self->resident;
    if (self->target.flags & 1) {
        ActionArgs args;
        ReplaceResidentAction(0, actor->secondaryStorage, actor, &args);
        return false;
    }
    if (self->target.flags & 2) {
        ActionTriple value = {};
        value.data.pair.first = 1;
        value.third = option;
        ActionArgs args(value);
        ReplaceResidentAction(13, actor->mainStorage, actor, &args);
    } else {
        ActionArgs args;
        ReplaceResidentAction(14, actor->mainStorage, actor, &args);
    }
    return true;
}
#else
static inline u8* Storage(void* self) {
    return Field<u8*>(self, 8) + 0x1B8;
}

extern "C" s32 AdvanceResidentTargetAction(void* self, u8 option) {
    u8 flags = Field<u8>(self, 0xE);
    if (!(flags & 1)) {
        if (flags & 2) {
            ActionTriple value;
            value.data = defaultActionTriplePair;
            value.third = defaultActionTripleThird;
            value.data.pair.first = 1;
            value.data.pair.second = 0;
            value.third = option;
            ActionArgs args(value);
            u8* storage = Storage(self);
            ReplaceResidentAction(13, storage, Field<void*>(self, 8), &args);
        } else {
            ActionArgs args;
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(14, resident + 0x1B8, resident, &args);
        }
        return 1;
    }
    ActionArgs args;
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(0, resident + 0x2D8, resident, &args);
    return 0;
}
#endif
