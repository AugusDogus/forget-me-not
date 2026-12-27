#include "dolphin/types.h"

struct ActionPair {
    s32 first;
    s32 second;
};

struct ActionContext {
    virtual ~ActionContext() {}

    s32 kind;
    ActionPair pair;

    ActionContext(s32 first, s32 second);
};

extern "C" {
extern s32 lbl_8034CC68;
extern s32 lbl_8034CC6C;
}

ActionContext::ActionContext(s32 first, s32 second) : kind(1) {
    ActionPair value = {};
    value.first = first;
    value.second = second;
    pair = value;
}

extern "C" ActionPair GetMotionOptionPair(const ActionContext* self) {
    ActionPair value;
    if (self->kind == 1) {
        value = self->pair;
    } else {
        value.first = lbl_8034CC68;
        value.second = lbl_8034CC6C;
    }
    return value;
}
