#include "game/Field.h"
#ifdef AWL_HOST
#include "game/EventFlags.h"
#include "game/RuntimeState.h"
#endif

extern "C" {
#ifdef AWL_HOST
void SetEventCounter(EventFlags* flags, s32 index, s32 count) {
    if (index >= 0 && index < EventFlags::CounterCount) {
        flags->counters[index] = count;
    }
}

void SetEventAnimalModelChanged(RuntimeState* state, s32 animalId, s8 changed) {
    if (animalId >= 49 && animalId <= 56) {
        state->modelChanged[animalId - 49] = changed;
    }
}
#else
void SetEventCounter(void* flags, s32 index, s32 count) {
    Field<s32[]>(flags, 0x11C)[index] = count;
}

void SetEventAnimalModelChanged(void* state, s32 animalId, s8 changed) {
    Field<s8[]>(state, 0x55B)[animalId] = changed;
}
#endif
}
