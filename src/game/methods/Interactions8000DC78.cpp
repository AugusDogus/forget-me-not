#include "game/SaveGame.h"

extern "C" {
GrassRecord* GetGrassPatchRecord(SaveGame* save, u32 index) {
    return &save->grass[index];
}

CropSave* GetSavedCropRecord(SaveGame* save, u32 index) {
    return &save->crops[index];
}
}
