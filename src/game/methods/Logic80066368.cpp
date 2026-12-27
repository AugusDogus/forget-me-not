#include "game/Field.h"

#ifdef AWL_HOST
#include "game/ResidentTarget.h"

struct ActionArgs {
    s32 type;
    ResidentTarget target;
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);

bool TryFinishResidentTargetTurn(ResidentTargetTurn* self, u32) {
    if (!self->settled || self->state != ResidentTargetTurn::Prepared) return false;
    Resident* actor = self->resident;
    ActionArgs args = {1, self->target};
    args.target.flags &= 0xF;
    args.target.motion = self->saved;
    void* storage = (args.target.flags & 1) ? actor->secondaryStorage : actor->mainStorage;
    ReplaceResidentAction(args.target.id == 0 ? 9 : 8, storage, actor, &args);
    return true;
}
}
#else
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

struct ActionArgs {
    s32 type;
    ActionTarget target;

    explicit ActionArgs(const ActionTargetData& data) : type(1) {
        ActionTargetData local = data;
        target = local.target;
    }
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);

extern const ActionTargetData emptyResidentActionTarget;
extern const u8 residentTargetRestoreMotionFlag;
extern const u8 residentScheduledTargetFlag;
extern const u8 residentTargetActivationFlag;
extern const u8 childTargetLookAtFlag;
}

static inline bool HasFlag(u8 flags, u32 bit) {
    return (flags & bit) != 0;
}

static inline ActionTargetData MakeTarget(s32 id, s32 first, u32 second, u32 third, u32 fourth,
                                          const ActionData& data) {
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
    return value;
}

extern "C" s32 TryFinishResidentTargetTurn(void* self) {
    if (Field<u8>(self, 0x31) && Field<s32>(self, 0x34) == 2) {
        s32 id = Field<s16>(self, 0xC);
        s32 action = 8;
        if (id == 0) {
            action = 9;
        }
        u8 flags = Field<u8>(self, 0xE);
        u8* storage = flags & 1 ? Field<u8*>(self, 8) + 0x2D8 : Field<u8*>(self, 8) + 0x1B8;
        bool fourth = HasFlag(flags, 8);
        bool third = HasFlag(flags, 4);
        bool second = HasFlag(flags, 2);
        ActionTargetData value =
            MakeTarget(id, flags & 1, second, third, fourth, Field<ActionData>(self, 0x20));
        ActionArgs args(value);
        ReplaceResidentAction(action, storage, Field<void*>(self, 8), &args);
        return 1;
    }
    return 0;
}
#endif
