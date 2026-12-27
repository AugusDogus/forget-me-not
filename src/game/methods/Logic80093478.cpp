#include "game/Directions.h"
#include "game/Geometry.h"
#include "game/Task.h"

struct OcclusionManager;

struct PlotRenderer {
    virtual ~PlotRenderer();
    virtual void Draw(const Mtx view, const Vec& point);
};

struct CropRenderer;

struct CropRenderMethods {
    u8 fields[0x48];
    void (CropRenderer::*position)(const Vec&, f32);
    void (CropRenderer::*prepare)();
};

struct CropRenderer : PlotRenderer {
    u8 fields[0xC4 - 4];
    CropRenderMethods* methods;
};

extern "C" {
extern OcclusionManager* gOcclusionManager;
bool AreBoundsInFrustum(OcclusionManager*, const Bounds*);
bool IsSphereInShadowView(OcclusionManager*, const Vec*, f32);
void BeginShadowShader(s32 mode);
void EndShadowShader();
void PreparePlotGraphicDraw(PlotRenderer*);
void PSMTXTrans(Mtx, f32, f32, f32);
}

struct PlotMask : PackedArray {
    PriorityBit operator[](u32 index);
};

template <u32 count> struct PlotGrid {
    template <bool centered> static Vec Position(f32 x, f32 y, f32 z) {
        Vec result = {0.0f, 0.0f, 0.0f};
        result.x = centered ? 0.5f + x : x;
        result.y = y;
        result.z = centered ? 0.5f + z : z;
        return result;
    }

    static void Coordinates(u32 i, u32 width, f32 startX, f32 startZ, f32& x, f32& z) {
        u32 row = i / width;
        u32 column = i % width;
        // Odd rows are staggered by one unit along Z.
        x = row + startX;
        z = startZ + (2.0f * column + (row & 1));
    }

    static void DrawPlots(const PackedArray* visible, const PackedArray* shadows, u32 width,
                          const Mtx view, CropRenderer* crop, PlotRenderer* soil, f32 startX,
                          f32 startZ, f32 y);
    static void CheckPlots(PlotMask* visible, PlotMask* shadows, u32 width, const Mtx, f32 startX,
                           f32 startZ, f32 y);
};

template <u32 count>
void PlotGrid<count>::DrawPlots(const PackedArray* visible, const PackedArray* shadows, u32 width,
                                const Mtx view, CropRenderer* crop, PlotRenderer* soil, f32 startX,
                                f32 startZ, f32 y) {
    (crop->*crop->methods->position)(origin, 270.0f);
    (crop->*crop->methods->prepare)();
    for (u32 i = 0; i < count; ++i) {
        if (!visible->Get(i)) {
            continue;
        }
        f32 x, z;
        Coordinates(i, width, startX, startZ, x, z);
        Mtx matrix;
        Vec corner = Position<false>(x, y, z);
        Vec center = Position<true>(x, y, z);
        PSMTXTrans(matrix, center.x, center.y, center.z);
        PSMTXConcat(view, matrix, matrix);
        if (shadows->Get(i)) {
            BeginShadowShader(1);
        }
        crop->Draw(matrix, center);
        if (shadows->Get(i)) {
            BeginShadowShader(0);
        }
        PreparePlotGraphicDraw(soil);
        soil->Draw(view, corner);
        if (shadows->Get(i)) {
            EndShadowShader();
        }
    }
}

template <u32 count>
void PlotGrid<count>::CheckPlots(PlotMask* visible, PlotMask* shadows, u32 width, const Mtx,
                                 f32 startX, f32 startZ, f32 y) {
    for (u32 i = 0; i < count; ++i) {
        f32 x, z;
        Coordinates(i, width, startX, startZ, x, z);
        Bounds bounds(x, y, z, 1.0f + x, 1.5f + y, 1.0f + z);
        (*visible)[i].value = AreBoundsInFrustum(gOcclusionManager, &bounds) ? 1 : 0;
        if ((*visible)[i].value != 0) {
            (*shadows)[i].value = IsSphereInShadowView(gOcclusionManager, &bounds.center, bounds.radius) ? 1 : 0;
        }
    }
}

template struct PlotGrid<8>;
template struct PlotGrid<36>;
