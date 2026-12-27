#include "game/FacilityFlags.h"
#include "game/Field.h"
#include "wlp0/states/MiniObjectFacility.h"

extern "C" {
static inline void EnterState(MiniObjectFacility* self, s32 next) {
    self->state = next;
    (self->*miniObjectFacilityTable[self->state].enter)();
}

static inline s32 CheckFacilityEvent(MiniObjectFacility* self, StateEvent* event) {
    if (event->kind != 10) {
        return 3;
    }
    if (Field<s32>(self, 0x104) == 0) {
        return 3;
    }
    switch (Field<s32>(self, 0xD0)) {
    case 0:
    case 3:
        if (Field<s32>(event, 8) == 0) {
            return 3;
        }
        break;
    }
    return 0;
}

#ifdef __MWERKS__
#pragma push
#pragma opt_propagation off
#endif
s32 DispatchMiniFacilityInteraction(MiniObjectFacility* self, StateEvent* event) {
    s32 eventKind = event->kind;
    if (CheckFacilityEvent(self, event) == 0) {
        Field<s32>(self, 0x108) = Field<s32>(event, 8);
        EnterState(self, 1);
        return 0;
    }
    if (eventKind == 2) {
        switch (Field<s32>(self, 0xD0)) {
        case 10:
        case 11:
            EnterState(self, 0x2F);
            return 0;
        }
    }
    s32 index = Field<s32>(self, 0xD0);
    const FacilityConfig& config = facilityInteractionConfigs[index];
    s32 configKind = config.kind;
    s32 kind = configKind == 4 ? config.parameter : 10;
    if (eventKind != kind) {
        return 3;
    }
    if (index == 2) {
        EnterState(self, 4);
        return 0;
    }
    switch (configKind) {
    case 1:
        EnterState(self, 6);
        break;
    case 2:
        EnterState(self, 5);
        break;
    case 3:
        if (config.parameter == 0x99) {
            Field<s32>(self, 0x108) = 0;
            EnterState(self, 0xC);
        } else {
            EnterState(self, 0x12);
        }
        break;
    case 0:
        EnterState(self, 1);
        break;
    case 4:
        switch (index) {
        case 4:
            EnterState(self, 0xE);
            break;
        case 15:
            EnterState(self, 0x24);
            break;
        case 17:
            EnterState(self, 0x3B);
            break;
        case 22:
            EnterState(self, 0x2E);
            break;
        case 23:
            EnterState(self, 0x2F);
            break;
        case 25:
            EnterState(self, 0x36);
            break;
        case 26:
        case 27:
            return 3;
        case 28:
            EnterState(self, 0x3D);
            break;
        case 29:
            EnterState(self, 0x44);
            break;
        }
        break;
    }
    return 0;
}
#ifdef __MWERKS__
#pragma pop
#endif
}
