#ifdef AWL_HOST
#include "game/states/ObjectFarm.h"

extern "C" {
u32 ConsumeCropFertilizer(CropSave*, u32);
s32 GetCropFertilizerLevel(CropSave*);
void AddCropFertilizerProgress(CropSave*, u32);

void ApplySoilFertilizer(ObjectFarm* self) {
    CropSave* save = self->Save();
    AddCropFertilizerProgress(save, ConsumeCropFertilizer(save, 15));
    self->ground.stage = GetCropFertilizerLevel(save);
}
}
#else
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
#endif
