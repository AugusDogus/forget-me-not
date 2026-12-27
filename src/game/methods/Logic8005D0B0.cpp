#include "game/Field.h"
#include "game/RoomActors.h"
#include "game/Task.h"

#ifdef AWL_HOST
#include "game/ResidentSlot.h"
#include "game/RuntimeState.h"

extern "C" {
ResidentSlot* GetActiveResidentDisplay(Resident*);
u32 GetMotionStepAction(const MotionSequence*);
void InitResidentMotionFlags(s32*, s32);

void GetResidentMotionFlags(s32* result, Resident* self) {
    ResidentSlot* display = GetActiveResidentDisplay(self);
    InitResidentMotionFlags(result, display ? GetMotionStepAction(&display->playback) : 0);
}

void AttachResidentForCarrying(Resident* self) {
    ResidentSlot* display = GetActiveResidentDisplay(self);
    gRuntimeState->carriedModel = display ? display->resources.model : NULL;
    self->flags[3].Set();
    self->flags[4].Set();
    self->object.enabled = false;
}
}
#else
struct ResidentStatus : Resident {
    u8 field154[8];
    PriorityMask flags;
};

extern "C" {
extern void* gResidentManager;
extern void* gRuntimeState;
void* FindSelectedResidentModel(void*, s32, s32);
s32 GetMotionStepAction(void*);
void InitResidentMotionFlags(s32*, s32);

static inline void* ActiveDisplay(Resident* self) {
    void* display = FindSelectedResidentModel(gResidentManager, self->id, 1);
    u8 active = 0;
    if (display) {
        active = Field<u8>(display, 0xC);
    }
    return active ? display : NULL;
}

void GetResidentMotionFlags(s32* result, Resident* self) {
    void* display = ActiveDisplay(self);
    InitResidentMotionFlags(result, display ? GetMotionStepAction(&Field<u8>(display, 0x54)) : 0);
}

static inline void UseFixedHeight(ResidentStatus* self) {
    self->flags[3].Set();
}

void AttachResidentForCarrying(ResidentStatus* self) {
    void* display = ActiveDisplay(self);
    Field<void*>(gRuntimeState, 0x3EC) = Field<void*>(display, 0x14);
    UseFixedHeight(self);
    self->flags[4].Set();
    Field<bool>(self, 0xD4) = false;
}
}
#endif
