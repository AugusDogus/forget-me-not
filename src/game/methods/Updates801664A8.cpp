#include "game/SaveGame.h"

extern "C" {
void GetSavedDogIds(s32* id, s32* model) {
    s32 modelId = 0x39;
    s32 dogId = gSaveGame->dogId;
    if (dogId == 0x27) {
        modelId = 0x38;
    }
    *id = dogId;
    *model = modelId;
}
}
