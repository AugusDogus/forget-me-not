#include "game/Field.h"

extern "C" {
s32 GetSavedCropRecord(s32, s32);
s32 ConsumeCropFertilizer(s32, s32);
s32 GetCropFertilizerLevel(s32);
void AddCropFertilizerProgress(s32, s32);
extern s32 gSaveGame;

void ApplySoilFertilizer(void* self) {
    s32 value;
    s8 value2;

    value = GetSavedCropRecord(gSaveGame, Field<u8>(self, 0x74));
    AddCropFertilizerProgress(value, ConsumeCropFertilizer(value, 0xF));
    value2 = GetCropFertilizerLevel(value);
    Field<s8>(self, 0x236) = value2;
}
}
