#include "game/Field.h"

extern "C" {
extern void* gRuntimeState;
extern void* gSaveGame;

void SyncPetFoodAvailability() {
    Field<u8>((void*)gRuntimeState, 0x3F4) = Field<u8>(gSaveGame, 0x299AA);
}
}
