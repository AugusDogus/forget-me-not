#include "game/Virtual.h"
#include "game/Field.h"

extern "C" {
void* GetActiveResidentAction(void*);

u8 IsActiveResidentActionReady(void* self) {
    typedef Method0<4, 0x2C, u8> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke();
}

u8 IsActiveResidentActionBusy(void* self) {
    typedef Method0<4, 0x30, u8> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke();
}

u8 HandleActiveResidentAction(void* self, s32 arg) {
    typedef Method1<4, 0x10, u8, s32> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke(arg);
}

u8 TryChangeActiveResidentAction(void* self, s32 arg) {
    typedef Method1<4, 0x14, u8, s32> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke(arg);
}

u8 TryInterruptActiveResidentAction(void* self, s32 arg) {
    typedef Method1<4, 0x18, u8, s32> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke(arg);
}
}

typedef Method0<4, 0xC, u8> ResidentAction;

extern "C" {
ResidentAction* GetResidentMainAction(void*);
ResidentAction* GetResidentPriorityAction(void*);
ResidentAction* GetResidentSecondaryAction(void*);

void* GetActiveResidentAction(void* self) {
    ResidentAction* first = GetResidentPriorityAction(Field<void*>(self, 8));
    ResidentAction* second = GetResidentSecondaryAction(Field<void*>(self, 8));
    ResidentAction* fallback = GetResidentMainAction(Field<void*>(self, 8));

    if (first->Invoke()) {
        if (second->Invoke()) {
            return fallback;
        }
        return second;
    }
    return first;
}
}

struct ActionArgs {
    s32 type;
    u8 payload[0x14];
};

extern "C" {
void* ReplaceResidentAction(s32, void*, void*, void*);

s32 AdvanceFallbackResidentAction(void* self) {
    ActionArgs args;
    args.type = 0;
    u8* resident = Field<u8*>(self, 8);
    ReplaceResidentAction(0xE, resident + 0x1B8, resident, &args);
    return 1;
}
}
