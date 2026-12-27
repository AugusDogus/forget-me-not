#include "dolphin/mtx.h"

struct MotionTarget {
    MotionTarget();
    MotionTarget(s32 actor, bool flags);
    MotionTarget(Vec position, bool flags);
    MotionTarget(const MotionTarget&);

    virtual ~MotionTarget() {}

    u8 data[0x14];
};

struct MotionAction {
    MotionAction();
    MotionAction(s32 id, void* data);
    MotionAction(const MotionAction&);

    virtual ~MotionAction() {}

    void* entry;
    void* data;
};

struct MotionRecord {
    u8 type;
    s32 actor;
    s16 action;
    u16 index;
    s32 value;
};

struct MotionCommand {
    u32* table;
    MotionRecord* record;
    void* data;
};

struct MotionBehavior {
    u32* table;
    MotionCommand* command;
};

extern "C" Vec UnpackMotionPosition(s32 packed);

extern "C" MotionTarget ReadMoveCommandDestination(const MotionBehavior* self) {
    const MotionRecord* record = self->command->record;
    switch (record->type) {
    case 1:
        return MotionTarget(record->value, false);
    case 2:
        return MotionTarget(record->value, true);
    case 3:
        return MotionTarget(UnpackMotionPosition(record->value), false);
    case 4:
        return MotionTarget(UnpackMotionPosition(record->value), true);
    default:
        return MotionTarget();
    }
}

extern "C" MotionAction ReadMoveCommandActionGroup(const MotionBehavior* self) {
    s16 action = self->command->record->action;
    return action < 0 ? MotionAction() : MotionAction(action, self->command->data);
}

extern "C" MotionTarget ReadTargetCommandDestination(const MotionBehavior* self) {
    const MotionRecord* record = self->command->record;
    return record->type == 1 ? MotionTarget(record->actor, false) : MotionTarget();
}
