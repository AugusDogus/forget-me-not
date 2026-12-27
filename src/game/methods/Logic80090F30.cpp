#include "dolphin/mtx.h"
#include "game/CropItem.h"
#include "game/Field.h"
#include "game/FarmPlots.h"
#include "game/MapObject.h"
#include "game/Virtual.h"
#include "game/Camera.h"
#include "game/PackedArray.h"

#ifdef AWL_HOST
#include "sdk/crop_field.h"

extern "C" bool CanCropGrowOnPlot(const CropGroup* self, const CropItem* crop) {
    return crop->GrowsOn(self->soil);
}

extern "C" void AttachCropPlotCollisions(CropField* self) {
    for (u32 i = 0; i < CropField::Count; ++i) {
        CropTile& plot = self->tiles[i];
#else
extern "C" bool CanCropGrowOnPlot(const void* self, const CropItem* crop) {
    u8 soilMask = Field<u8>(self, 8);
    return crop->GrowsOn(soilMask);
}

namespace {
struct CropPlot {
    u8 data[0x4C];
    Vec position;
    u8 data58[0x23C - 0x58];
    MapObject collision;
    u8 data2F0[0x18];
};
} // namespace

extern "C" void AttachCropPlotCollisions(void* self) {
    for (u32 i = 0; i < FarmPlots::Count; ++i) {
        CropPlot& plot = Field<CropPlot*>(self, 0x4C)[i];
#endif
        MapObject& object = plot.collision;
        object.kind = 1;
        object.transformed = false;
        object.position.x = plot.position.x;
        object.position.y = plot.position.y;
        object.position.z = plot.position.z;
        object.SetRadius(0.2f);
        object.Attach();
    }
}

#ifdef AWL_HOST
extern "C" void DetachCropPlotCollisions(CropField* self) {
    for (u32 i = 0; i < CropField::Count; ++i) {
        self->tiles[i].collision.Detach();
    }
}

typedef CropField PlotLayers;
#else
namespace {
struct Plot {
    u8 data[0x308];
};
} // namespace

extern "C" void DetachCropPlotCollisions(void* self) {
    typedef Method0<0x10, 0x10, void> PlotObject;
    for (u32 i = 0; i < 210; ++i) {
        Plot& plot = Field<Plot*>(self, 0x4C)[i];
        Field<PlotObject>(&plot, 0x23C).Invoke();
    }
}

namespace {
struct PlotLayers {
    u8 data[0xE4];
    PackedArray visibleSmall;
    u8 gap[0x194 - 0xE4 - sizeof(PackedArray)];
    PackedArray activeSmall;
};
} // namespace
#endif

extern "C" {
void CheckSmallCropGridVisibility(PackedArray*, PackedArray*, s32, MtxPtr, f32, f32, f32);
extern f32 lbl_80346EF4;
extern f32 lbl_80346EF8;
extern f32 lbl_80346EFC;

void UpdateSmallCropDisplayVisibility(PlotLayers* self) {
    self->visibleSmall.Clear();
    self->activeSmall.Clear();
    CheckSmallCropGridVisibility(&self->visibleSmall, &self->activeSmall, 2, gCamera->View(), lbl_80346EF4, lbl_80346EF8,
                lbl_80346EFC);
}
}

#ifdef AWL_HOST
extern "C" void DrawCropGraphic(CropGraphic* self, const Mtx view) {
    (self->*self->handlers->draw)(view);
}
#else
namespace {
struct CropGraphic;

struct CropHandlers {
    u8 other[0x60];
    void (CropGraphic::*draw)(const Mtx);
};
} // namespace

extern "C" void DrawCropGraphic(CropGraphic* self, const Mtx view) {
    CropHandlers* handlers = Field<CropHandlers*>(self, 0xC4);
    (self->*handlers->draw)(view);
}
#endif

extern "C" {
void ResetCropGraphic(void*);
void ResetPlotGraphic(void*);

#ifdef AWL_HOST
void EnterInactiveFarmPlot(ObjectFarm* self) {
    ResetCropGraphic(&self->visual);
    ResetPlotGraphic(&self->ground);
    self->collision.enabled = 0;
}
#else
void EnterInactiveFarmPlot(u8* self) {
    ResetCropGraphic(self + 0xAC);
    ResetPlotGraphic(self + 0x22C);
    Field<u8>(self, 0x250) = 0;
}
#endif
}
