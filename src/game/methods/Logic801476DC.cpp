#include "game/Virtual.h"
#include "game/Field.h"

struct MotionTarget {
    u32* table;
    u8 data[0x14];
};

struct MotionPath {
    u32* table;
    s32 argument;
    void* entry;
    void* data;
};

struct MotionAction {
    u32* table;
    void* entry;
    void* data;
};

struct MotionBehavior : VirtualSlots<0, 0x1C> {
    virtual MotionTarget Target() const = 0;
    virtual MotionPath Path() const = 0;
    virtual MotionAction Action() const = 0;
};

extern "C" MotionTarget GetMotionCommandDestination(const void* self) {
    return Field<MotionBehavior>(self, 0x14).Target();
}

extern "C" MotionPath GetMotionCommandWeights(const void* self) {
    return Field<MotionBehavior>(self, 0x14).Path();
}

extern "C" MotionAction GetMotionCommandActionGroup(const void* self) {
    return Field<MotionBehavior>(self, 0x14).Action();
}
