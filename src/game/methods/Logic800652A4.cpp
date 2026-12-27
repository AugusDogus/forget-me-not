#include "dolphin/types.h"

struct ActionData {
    s32 kind;
    s32 values[3];
};

extern const ActionData defaultActionData = {0, {0, 0, 0}};

struct ActionTarget {
    s16 id;
    u8 flags;
    ActionData data;
};

union ActionTargetData {
    ActionTarget target;
    u32 words[5];
};

extern "C" {
extern const ActionTargetData emptyResidentActionTarget;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentScheduledTargetFlag;
extern const u8 residentTargetActivationFlag;
extern const u8 childTargetLookAtFlag;

ActionTargetData* MakeResidentActionTarget(ActionTargetData* out, s16 id, bool first, bool second, bool third,
                              bool fourth, const ActionData& data) {
    ActionTargetData value = emptyResidentActionTarget;
    value.target.id = id;
    u32 flags = 0;
    if (first) {
        flags |= residentTargetRestoreMotionFlag;
    }
    if (second) {
        flags |= residentScheduledTargetFlag;
    }
    if (third) {
        flags |= residentTargetActivationFlag;
    }
    if (fourth) {
        flags |= childTargetLookAtFlag;
    }
    value.target.flags = flags;
    value.target.data = data;
    *out = value;
    return out;
}
}

struct ActionPair {
    u8 first;
    u8 second;
};

union PairData {
    ActionPair pair;
    u16 packed;
};

extern "C" {
extern const PairData defaultResidentActionPair;

PairData* MakeResidentActionPair(PairData* out, u8 first, u8 second) {
    PairData value = defaultResidentActionPair;
    value.pair.first = first;
    value.pair.second = second;
    *out = value;
    return out;
}
}
