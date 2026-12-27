#include "game/CropItem.h"
#include "game/CropModels.h"
#include "game/Field.h"
#ifdef AWL_HOST
#include "game/CropGraphic.h"
#include "game/RideAnimal.h"
#include "sdk/grass.h"
#else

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
#endif

extern "C" {
s32 GetCropModelVariant(const CropItem*);
#ifdef AWL_HOST
s32 ChooseNextHorseDialogue(Horse*, s32*);
#else
s32 ChooseNextHorseDialogue(void*, s32*);
#endif
bool TryOpenDialogueWindow(void*, s32, s32, u32, s32, s32, u8, void (*)(u32));
void SetDialogueArgument(void*, s32, s32);
extern const s8 lbl_8025006C[][4];
extern u8* gDialogTask;

#ifdef AWL_HOST
CropModel* GetFoliageCropModel(const CropGraphic* graphic, const CropItem& crop) {
    return &graphic->models->foliage[GetCropModelVariant(&crop)];
}

CropModel* GetRootCropModel(const CropGraphic* graphic, const CropItem& crop) {
    return &graphic->models->roots[GetCropModelVariant(&crop)];
}
#else
CropModel* GetFoliageCropModel(const void* graphic, const CropItem* crop) {
    CropModels* models = Field<CropModels*>(graphic, 4);
    return &models->foliage[GetCropModelVariant(crop)];
}

CropModel* GetRootCropModel(const void* graphic, const CropItem* crop) {
    CropModels* models = Field<CropModels*>(graphic, 4);
    return &models->roots[GetCropModelVariant(crop)];
}

#endif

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

#ifdef AWL_HOST
void OpenNextHorseDialogue(RideAnimal* controller) {
    void* dialog = gDialogTask;
    SetDialogueArgument(dialog, 0, controller->data->id - 0x31);
    s32 message = ChooseNextHorseDialogue(controller->data, &controller->dialogueStep);
#else
void OpenNextHorseDialogue(u8* controller) {
    void* dialog = gDialogTask;
    u8*& horse = Field<u8*>(controller, 0xD0);
    SetDialogueArgument(dialog, 0, Field<s32>(horse, 8) - 0x31);
    s32 message = ChooseNextHorseDialogue(horse, &Field<s32>(controller, 0x268));
#endif
    if (message != -1) {
        TryOpenDialogueWindow(dialog, 1, 0x33, message, -1, 0x70, 0, NULL);
    }
}
}
