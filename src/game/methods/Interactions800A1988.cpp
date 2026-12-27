#include "game/CropItem.h"
#include "game/CropModels.h"
#include "game/Field.h"

namespace {
struct GrassDraw {
    s32 growth;
    s32 texture;
    u16 index;
};

struct GrassList {
    virtual ~GrassList();
    u32 count;
    GrassDraw entries[572];
};
}

extern "C" {
s32 GetCropModelVariant(const CropItem*);
s32 ChooseNextHorseDialogue(void*, s32*);
bool TryOpenDialogueWindow(void*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetDialogueArgument(void*, s32, s32);
extern const s8 lbl_8025006C[][4];
extern u8* gDialogTask;

CropModel* GetFoliageCropModel(const void* graphic, const CropItem* crop) {
    CropModels* models = Field<CropModels*>(graphic, 4);
    return &models->foliage[GetCropModelVariant(crop)];
}

CropModel* GetRootCropModel(const void* graphic, const CropItem* crop) {
    CropModels* models = Field<CropModels*>(graphic, 4);
    return &models->roots[GetCropModelVariant(crop)];
}

s32 GetPlotTextureIndex(s32 soil, s32 state) {
    return lbl_8025006C[soil][state];
}

void AppendGrassDraw(GrassList* visible, const GrassDraw& draw) {
    GrassDraw& entry = visible->entries[visible->count];
    entry.growth = draw.growth;
    entry.texture = draw.texture;
    entry.index = draw.index;
    ++visible->count;
}

void OpenNextHorseDialogue(u8* controller) {
    void* dialog = gDialogTask;
    u8*& horse = Field<u8*>(controller, 0xD0);
    SetDialogueArgument(dialog, 0, Field<s32>(horse, 8) - 0x31);
    s32 message = ChooseNextHorseDialogue(horse, &Field<s32>(controller, 0x268));
    if (message != -1) {
        TryOpenDialogueWindow(dialog, 1, 0x33, message, -1, 0x70, 0, NULL);
    }
}
}
