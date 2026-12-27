#include "game/Field.h"

extern "C" {
void SetEventCounter(void* flags, s32 index, s32 count) {
    Field<s32[]>(flags, 0x11C)[index] = count;
}

void SetEventAnimalModelChanged(void* state, s32 animalId, s8 changed) {
    Field<s8[]>(state, 0x55B)[animalId] = changed;
}
}
