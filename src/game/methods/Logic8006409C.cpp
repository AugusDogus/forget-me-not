#include "game/IdMapController.h"
#include "game/Virtual.h"

extern "C" void AppendResidentScheduleFilter(IdCandidates* self, const u32& key) {
    self->keys[self->count] = key;
    ++self->count;
}

extern "C" {
void* GetActiveResidentAction(void*);

void QueryActiveResidentAction(void* self, s32 arg) {
    typedef Method1<4, 0x34, void, s32> Action;
    static_cast<Action*>(GetActiveResidentAction(self))->Invoke(arg);
}

u8 AdvanceActiveResidentAction(void* self, bool enabled) {
    typedef Method1<4, 0x1C, u8, bool> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke(enabled);
}

u8 TestActiveResidentAction(void* self) {
    typedef Method0<4, 0x28, u8> Action;
    return static_cast<Action*>(GetActiveResidentAction(self))->Invoke();
}
}
