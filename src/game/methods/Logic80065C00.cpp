#include "game/Field.h"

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

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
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

    union {
        ActionPair pair;
        ActionTarget target;
        ActionEntry entry;
    };

    ActionArgs() : type(0) {}

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }

    explicit ActionArgs(const PairData& data) : type(4) {
        PairData local = data;
        pair = local.pair;
    }

    explicit ActionArgs(const ActionEntryData& data) : type(9) {
        ActionEntryData local = data;
        entry = local.entry;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);
}

extern "C" const PairData defaultResidentActionPair;

extern "C" s32 AdvanceResidentTargetInteraction(void* self) {
    switch (Field<s32>(self, 0x20)) {
    case 1: {
        ActionArgs args(Field<ActionTargetData>(self, 0xC));
        u8* resident = Field<u8*>(self, 8);
        ReplaceResidentAction(7, resident + 0x1B8, resident, &args);
        return 1;
    }
    case 2:
        if (Field<u8>(self, 0xE) & 2) {
            PairData value = defaultResidentActionPair;
            value.pair.first = 1;
            value.pair.second = 1;
            ActionArgs args(value);
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(10, resident + 0x1B8, resident, &args);
        } else {
            ActionArgs args;
            u8* resident = Field<u8*>(self, 8);
            ReplaceResidentAction(15, resident + 0x1B8, resident, &args);
        }
        return 1;
    default:
        return 0;
    }
}
