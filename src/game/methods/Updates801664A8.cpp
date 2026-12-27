#include "game/Field.h"

extern "C" {
extern void* gSaveGame;

void GetSavedDogIds(s32* id, s32* model) {
    s32 modelId = 0x39;
    s32 dogId = Field<s32>(gSaveGame, 0x29A60);
    if (dogId == 0x27) {
        modelId = 0x38;
    }
    *id = dogId;
    *model = modelId;
}
}
