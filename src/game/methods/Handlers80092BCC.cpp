#include "dolphin/mtx.h"
#include "game/Field.h"
#include "game/PackedArray.h"
#ifdef AWL_HOST
#include "sdk/crop_field.h"
#endif

struct Camera;
struct CropSave;
struct StateEvent;
struct ObjectFarm;

#ifndef AWL_HOST
struct CropRowMask : PackedArray {
    u8 storage[5];
};

struct CropSmallMask : PackedArray {
    u8 storage[1];
};

struct CropPlant {
    u8 data[0x180];
};

struct CropGround {
    u8 data[0xB];
    u8 moisture;
    u8 edges;
};

struct CropField {
    static const u32 Count = 210;

    u8 data00[0x84];
    CropRowMask visibleRows[3];
    CropSmallMask visibleSmall;
    u8 data100[0x134 - 0x100];
    CropRowMask activeRows[3];
    CropSmallMask activeSmall;
    u8 data1B0[0x460 - 0x1B0];
    CropPlant plants[4];
    CropGround ground;
};
#endif

extern "C" {
CropSave* GetSavedCropRecord(void*, u32);
CropSave* GetCropActorSave(ObjectFarm*);
s32 EnterCropActorState(ObjectFarm*, s32, StateEvent*);
void DrawSmallCropGrid(const PackedArray*, const PackedArray*, u32, const Mtx, CropPlant*,
                       CropGround*, f32, f32, f32);
void DrawCropRowGrid(const PackedArray*, const PackedArray*, u32, const Mtx, CropPlant*,
                     CropGround*, f32, f32, f32);
void CheckCropRowGridVisibility(PackedArray*, PackedArray*, u32, const Mtx, f32, f32, f32);
bool HasVisibleSmallCropPlots(PackedArray*);
bool HasVisibleCropRowPlots(PackedArray*);
bool RollCropStageAdvance(const CropSave*);
bool IsCropCrowded(CropSave*);
bool RollCropCrowdingExpiry(CropSave*);
bool HasTilledPlotExpired(CropSave*);
MtxPtr GetCameraView(Camera*);
extern void* gSaveGame;
extern Camera* gCameraAlias;

bool HasCrowdedCrops() {
    void* save = gSaveGame;
    for (u32 i = 0; i < CropField::Count; ++i) {
        if (IsCropCrowded(GetSavedCropRecord(save, i))) {
            return true;
        }
    }
    return false;
}

void CheckCropRowVisibility(CropField*, PackedArray* visible, PackedArray* shadows, MtxPtr view,
                            f32 startX, f32 height) {
    CheckCropRowGridVisibility(visible, shadows, 6, view, startX, 200.0f, height);
}

void DrawCropDisplayRows(CropField* self) {
    MtxPtr view = GetCameraView(gCameraAlias);
    if (HasVisibleCropRowPlots(&self->visibleRows[0])) {
        DrawCropRowGrid(&self->visibleRows[0], &self->activeRows[0], 6, view,
                        &self->plants[0], &self->ground, 171.0f, 200.0f, 12.0f);
    }
    if (HasVisibleCropRowPlots(&self->visibleRows[1])) {
        DrawCropRowGrid(&self->visibleRows[1], &self->activeRows[1], 6, view,
                        &self->plants[1], &self->ground, 163.0f, 200.0f, 11.5f);
    }
    if (HasVisibleCropRowPlots(&self->visibleRows[2])) {
        DrawCropRowGrid(&self->visibleRows[2], &self->activeRows[2], 6, view,
                        &self->plants[2], &self->ground, 155.0f, 200.0f, 11.0f);
    }
}

void DrawSmallCropDisplay(CropField* self) {
    if (HasVisibleSmallCropPlots(&self->visibleSmall)) {
        DrawSmallCropGrid(&self->visibleSmall, &self->activeSmall, 2, GetCameraView(gCameraAlias),
                          &self->plants[3], &self->ground, 131.0f, 96.0f, 8.6f);
    }
}

void TryExpireTilledPlot(ObjectFarm* self) {
    if (HasTilledPlotExpired(GetCropActorSave(self))) {
        EnterCropActorState(self, 1, NULL);
    }
}

void TryAdvanceTreeGrowthStage2(ObjectFarm* self, u32 events) {
    if (events & 0x30) {
        CropSave* plot = GetCropActorSave(self);
        if (RollCropCrowdingExpiry(plot)) {
            EnterCropActorState(self, 2, NULL);
            return;
        }
        if (RollCropStageAdvance(plot)) {
            EnterCropActorState(self, 0x16, NULL);
        }
    }
}

s32 SetCropPlotState(CropSave* plot, s32 state) {
#ifdef AWL_HOST
    plot->field07 = state;
    return static_cast<s8>(plot->field07);
#else
    Field<u8>(plot, 7) = state;
    return Field<s8>(plot, 7);
#endif
}

s32 SetPreviousCropPlotState(CropSave* plot, s32 state) {
#ifdef AWL_HOST
    plot->field08 = state;
    return static_cast<s8>(plot->field08);
#else
    Field<u8>(plot, 8) = state;
    return Field<s8>(plot, 8);
#endif
}
}
