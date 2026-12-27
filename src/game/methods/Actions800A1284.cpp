#include "game/CropGraphic.h"
#include "game/CropModels.h"
#include "game/Field.h"
#include "game/Scene.h"

struct FieldManager;
#ifdef AWL_HOST
#include "game/RideAnimal.h"
typedef SaveGame GrassSave;
#else
struct GrassSave;

struct GrassRecord {
    virtual ~GrassRecord();
    u16 growth;
    u8 variant;
};

struct HorseMovement {
    u8 field00[0x10];
    f32 speed;
    u8 field14[0x14];
    Vec position;
    Vec direction;
    s32 room;
    bool arrived;
};

struct Horse {
    u8 field00[0x24];
    HorseMovement movement;
};

struct AnimalAction {
    s32 motion;
    s32 mode;
    u16 sound;
    s32 effect;
};

struct RideAnimal {
    u8 field00[0xD0];
    Horse* data;
    s32 state;
    u8 fieldD8[0x1EC - 0xD8];
    f32 targetSpeed, speed, acceleration;
    Vec velocity;
    AnimalAction action;
    s32 previousState;
};
#endif

extern "C" {
GrassRecord* GetGrassPatchRecord(GrassSave*, u32);
CropItem& AssignCropItem(CropItem*, const CropItem&);
void SetGrassVariant(GrassRecord*, s32);
void SetHorseState(RideAnimal*, s32);
void ExecuteHorseCommand(RideAnimal*, s32);
void PlayHorseAction(RideAnimal*, const AnimalAction*);
void ResolveHorseIllnessCountdown(Horse*);
s32 ChooseHorseStaminaMotion(Horse*);
void DrawActorModelNodes(ActorModel*);
void SetGplInstanceTexture(GplInstance*, u32, TextureEntry*);
void SetDisplayMatrixSlot(u32, const Mtx);
TextureEntry* GetTexturePaletteEntry(TexturePalette*, u32);
#ifndef AWL_HOST
extern GrassSave* gSaveGame;
#endif
extern SceneController* gSceneController;
extern const u8 lbl_8034A828;
extern const u8 lbl_8034A829;
extern const u8 lbl_8034A82A;
extern const u8 lbl_8034A82B;

void SetFoliageCropItem(CropGraphic* self, const CropItem& crop) {
    SetCropGraphicItem(self, crop, GetFoliageCropModel(self, crop));
}

void SetFoliageCropCondition(CropGraphic* self, s32 condition) {
    SetCropGraphicCondition(self, condition, GetFoliageCropModel(self, self->crop));
}

void SetFoliageCropLayers(CropGraphic* self, const PackedArray& layers) {
    UpdateCropGraphicLayers(self, layers, GetFoliageCropModel(self, self->crop));
}

s32 GetFoliageCropAnimation(s32 stage, s32 previousStage) {
    switch (stage) {
    case 1:
        return 0;
    case 2:
        return 1;
    case 3:
        return 2;
    case 4:
        return 3;
    case 5:
        return 4;
    }
    switch (previousStage) {
    case 3:
        return 5;
    case 4:
        return 6;
    default:
        return 7;
    }
}

void SetRootCropItem(CropGraphic* self, const CropItem& crop) {
    SetCropGraphicItem(self, crop, GetRootCropModel(self, crop));
}

void SetRootCropCondition(CropGraphic* self, s32 condition) {
    SetCropGraphicCondition(self, condition, GetRootCropModel(self, self->crop));
}

void SetRootCropLayers(CropGraphic* self, const PackedArray& layers) {
    UpdateCropGraphicLayers(self, layers, GetRootCropModel(self, self->crop));
}

void SetTreeAItem(CropGraphic* self, const CropItem& crop) {
    AssignCropItem(&self->crop, crop);
}

void SetTreeAStage(CropGraphic* self, s32 stage) {
    SetTreeAGrowthStage(self, stage);
}

void SetTreeASeason(CropGraphic* self, s32 season) {
    SetGplInstanceTexture(self->object, 1,
                          GetTexturePaletteEntry(self->models->treeModels.treePalettes[1], 0));
    self->season = season;
}

void SetTreeALayers(CropGraphic* self, const PackedArray& layers) {
    UpdateTreeALayers(self, layers);
}

void SetTreeBItem(CropGraphic* self, const CropItem& crop) {
    AssignCropItem(&self->crop, crop);
}

void SetTreeBStage(CropGraphic* self, s32 stage) {
    SetTreeBGrowthStage(self, stage);
}

void SetTreeBLayers(CropGraphic* self, const PackedArray& layers) {
    UpdateTreeBLayers(self, layers);
}

void ConfigurePlotGraphic(PlotGraphic* self, s32 soil, s32 state, s32 stage, s32 color) {
    self->soil = soil;
    self->state = state;
    self->stage = stage;
    self->color = color;
}

void SetPlotGraphicEdges(PlotGraphic* self, bool minX, bool maxX, bool minZ, bool maxZ) {
    self->edges = 0;
    if (minX) {
        self->edges |= lbl_8034A828;
    }
    if (maxX) {
        self->edges |= lbl_8034A829;
    }
    if (minZ) {
        self->edges |= lbl_8034A82A;
    }
    if (maxZ) {
        self->edges |= lbl_8034A82B;
    }
}

s32 GetPlotMeshIndex(s32 state, s32 stage) {
    switch (state) {
    case 1:
        return 1;
    case 2:
        switch (stage) {
        case 1:
            return 6;
        case 2:
            return 5;
        case 3:
            return 4;
        default:
            return 2;
        }
    case 3:
        return 3;
    default:
        return 0;
    }
}

void ResetSpringGrassVariants(FieldManager*, u32 day) {
    if (day == 0) {
        GrassSave* save = gSaveGame;
        for (u32 patch = 0; patch < 572; ++patch) {
            SetGrassVariant(GetGrassPatchRecord(save, patch), 0);
        }
    }
}

u16 SetGrassGrowth(GrassRecord* self, u32 growth) {
    self->growth = growth;
    if (self->growth > 450U) {
        self->growth = 450;
    }
    return self->growth;
}

void StopMountedMovement(RideAnimal* self) {
    self->targetSpeed = 0.0f;
    self->speed = 0.0f;
}

bool IsHorseBeingRidden(const RideAnimal* self) {
    s32 state = self->state;
    if (state == 10 || static_cast<u32>(state) - 11 <= 5 || state == 17) {
        return true;
    }
    return false;
}

u8 ShouldPauseRidingForScene(const RideAnimal* self) {
    if (IsHorseBeingRidden(self) == 1) {
#ifdef AWL_HOST
        u8 pause = gSceneController->current->id == 1;
#else
        u8 pause = Field<s32>(gSceneController->current, 4) == 1;
#endif
        if (pause == 1) {
            return 1;
        }
    }
    return 0;
}

void UpdateRestingHorseIllness(RideAnimal* self) {
    ResolveHorseIllnessCountdown(self->data);
}

void UpdateHorseStaminaRest(RideAnimal* self) {
    ExecuteHorseCommand(self, ChooseHorseStaminaMotion(self->data));
}

void FinishHorsePlayerApproach(RideAnimal* self) {
    if (self->data->movement.arrived) {
        SetHorseState(self, 3);
    }
}

void PlayHorseArrivalAction(RideAnimal* self) {
    PlayHorseAction(self, &self->action);
}

void ResumeHorseAfterRestDialogue(RideAnimal* self) {
    SetHorseState(self, self->previousState);
}

void PlayHorseFeedOfferReaction(RideAnimal* self) {
    PlayHorseAction(self, &self->action);
}

void PlayHorseMedicineReaction(RideAnimal* self) {
    PlayHorseAction(self, &self->action);
}

void DrawTreeA(CropGraphic* self, const Mtx view) {
    SetDisplayMatrixSlot(1, view);
    DrawActorModelNodes(self->model);
}

void DrawTreeB(CropGraphic* self, const Mtx view) {
    SetDisplayMatrixSlot(1, view);
    DrawActorModelNodes(self->model);
}
}
