#include "game/ActorModel.h"
#include "game/Directions.h"
#include "game/Screen.h"
#include "game/Task.h"
#include "game/TextureBlocks.h"

#ifdef AWL_HOST
#include "game/ModelPreview.h"
namespace PreviewRendering {
typedef ResidentResources Render;
typedef ModelPreview View;
#else
namespace PreviewDraw {
struct Render {
    s32 state;
    ActorModel* model;
};

struct Character {
    u8 data[0x10];
    Render render;
};

struct View {
    u8 data[8];
    f32 x;
    f32 y;
    Vec rotation;
    u8 data1C[0x70];
    s32 id;
    s32 kind;
    s32 variant;
    s32 field98;
    Character* character;
    Character* animal;
    Character* guest;
    s32 fieldA8;
    GplInstance* ground;
    GplInstance* item;
    f32 depth;
    f32 width;
    f32 height;
    f32 scale;
    f32 angle;
    f32 radius;
    bool active;
    bool flagCD;
    bool visible;

    bool HasActor() const {
        bool visible = false;
        if (kind != 0 && kind != 6) {
            visible = true;
        }
        return visible;
    }

    Render* GetRender() const {
        switch (kind) {
        case 1:
            if (character) {
                return &character->render;
            }
            break;
        case 2:
        case 3:
            if (animal) {
                return &animal->render;
            }
            break;
        case 4:
            if (guest) {
                return &guest->render;
            }
            break;
        }
        return NULL;
    }
};

#endif

#ifdef AWL_HOST
typedef PreviewDraw<1> OverlayTask;
#else
struct OverlayTask : DrawTask {
    View* owner;
};
#endif

extern const Vec interfaceOrigin = {0.0f, 0.0f, 0.0f};
extern const Vec lightDirection = {0.2f, -1.0f, -1.0f};
extern const Vec defaultTransforms[9] = {
    {0.0f, 1.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    {1.0f, 1.0f, 1.0f},
    {1.0f, 1.0f, 1.0f},
};
extern const Vec layoutOrigin = {0.0f, 0.0f, 0.0f};
extern const Vec layoutAxes[3] = {};
extern const Vec transformOrigin = {0.0f, 0.0f, 0.0f};
extern const Vec transformAngles = {0.0f, 0.0f, 0.0f};
extern const Vec transformScale = {1.0f, 1.0f, 1.0f};
static const f32 focalTable[5] = {
    34783.71875f, 26087.791015625f, 34783.71875f, 34783.71875f, 34783.71875f,
};
static const f32 extentTable[5] = {2.2f, 1.5f, 2.2f, 0.8f, 0.8f};
extern const Vec modelOrigin = {0.0f, 0.0f, 0.0f};
extern const Vec itemOrigin = {0.0f, 0.0f, 0.0f};
extern const Vec corners[4] = {
    {-1.0f, 0.0f, -1.0f},
    {1.0f, 0.0f, -1.0f},
    {-1.0f, 0.0f, 1.0f},
    {1.0f, 0.0f, 1.0f},
};
static const Vec upVector = {0.0f, 1.0f, 0.0f};

extern const Vec itemUp = {0.0f, 1.0f, 0.0f};
extern const Vec panelOffset = {0.0f, 0.0f, 0.0f};
extern const Vec targetPanelOffset = {0.0f, 0.0f, 0.0f};

typedef f32 Projection[4][4];

extern "C" {
double tan(double);
void C_MTXFrustum(Projection, f32, f32, f32, f32, f32, f32);
void GXGetViewportv(f32*);
extern u8 menuLight[];
extern GXColor menuDiffuseLightColor;
extern GXColor lbl_803477BC;
extern void* gParticleManager;
void UpdateParticleSystem(void*, s32);
void DrawParticleSystem(void*, Mtx, u32);
void SetLightSpotParameters(void*, s32, f32);
void SetLightDistanceAttenuation(void*, s32, f32, f32);
void SetLightColor(void*, const GXColor*);
void TransformLightToView(void*, Mtx);
void ClearDisplayLights();
void AddDiffuseLight(void*);
#ifdef AWL_HOST
void SetAmbientLighting(GXColor);
#else
void SetAmbientLighting(const GXColor*);
#endif
void BeginShadowShader(s32);
void EndShadowShader();
void RestoreTevStageSwaps();
}

static inline void SetFrustum(View* self, Projection projection, f32 focal) {
    s32 x = (640 - gScreen->mode->fbWidth) / 2;
    s32 y = (480 - gScreen->mode->efbHeight) / 2;
#ifdef AWL_HOST
    C_MTXFrustum(projection, -(y - 240 - self->position.y) / focal, -(240 - y - self->position.y) / focal,
                 (x - 320 - self->position.x) / focal, (320 - x - self->position.x) / focal, 1.0f, 1024.0f);
#else
    C_MTXFrustum(projection, -(y - 240 - self->y) / focal, -(240 - y - self->y) / focal,
                 (x - 320 - self->x) / focal, (320 - x - self->x) / focal, 1.0f, 1024.0f);
#endif
}

static inline void SetCamera(View* self, Mtx camera, Projection projection) {
    f32 angle = self->angle;
    s32 mode = self->variant;
    bool usePreset = self->visible;
    f32 zoom = self->radius;
    f32 width = self->scale;
    f32 height = self->height;
    Vec position = origin;
    Vec target = position;
    Vec eye = position;
    Vec up = upVector;
    f32 cot = 1.0f / f32(tan(0.017453292f * angle));
    f32 focal;
    f32 extent;
    if (usePreset) {
        // Active actors have modes 1 through 4. Clearing a preview sets both kind and mode to 6.
        if (mode != 6) {
            focal = focalTable[mode];
            extent = extentTable[mode];
        }
    } else if (height < width) {
        focal = 320.0f * cot;
        extent = width;
    } else {
        focal = 240.0f * cot;
        extent = height;
    }
    eye.z = extent * focal / zoom;
    C_MTXLookAt(camera, &eye, &up, &target);
    SetFrustum(self, projection, focal);
}

static inline void SetViewport(View* self, Projection projection, f32* saved, f32* viewport) {
    GXGetProjectionv(saved);
    GXGetViewportv(viewport);
    GXSetProjection(projection, GX_PERSPECTIVE);
    f32 depth = 0.0009765625f * self->depth;
#ifdef AWL_HOST
    // Model previews can draw before the centered menu pass begins.
    gScreen->UpdateViewport(0.0f, depth > 1.0f ? 1.0f : depth);
#else
    GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], 0.0f,
                  depth > 1.0f ? 1.0f : depth);
#endif
}

static inline void Restore(f32* saved, f32* viewport) {
    GXSetProjectionv(saved);
    GXSetViewport(viewport[0], viewport[1], viewport[2], viewport[3], viewport[4], viewport[5]);
}

extern "C" s32 DrawModelPreviewParticles(OverlayTask* task, u32) {
    View* self = task->owner;
    if (self->HasActor()) {
        Mtx camera;
        Projection projection;
        f32 viewport[6];
        f32 saved[7];

        SetCamera(self, camera, projection);
        SetViewport(self, projection, saved, viewport);
        UpdateParticleSystem(gParticleManager, 0);
        DrawParticleSystem(gParticleManager, camera, 0xFFFF);
        Restore(saved, viewport);
    }
    return 0;
}

extern "C" s32 DrawActorModelPreview(View* self, u32) {
    if (self->HasActor()) {
        Render* render = self->GetRender();
        Projection projection;
        Mtx camera;
        f32 saved[7];
        f32 viewport[6];

        SetCamera(self, camera, projection);
        TransformLightToView(menuLight, camera);
        SetLightSpotParameters(menuLight, 0, 0.0f);
        SetLightDistanceAttenuation(menuLight, 0, 0.0f, 0.0f);
        GXColor color = menuDiffuseLightColor;
        SetLightColor(menuLight, &color);
        ClearDisplayLights();
        AddDiffuseLight(menuLight);
        GXColor ambient = lbl_803477BC;
#ifdef AWL_HOST
        SetAmbientLighting(ambient);
#else
        SetAmbientLighting(&ambient);
#endif
        SetViewport(self, projection, saved, viewport);
        render->model->Draw(camera, 0);
        Restore(saved, viewport);
    }
    return 0;
}

extern "C" s32 DrawPreviewGround(View* self) {
    if (self->HasActor()) {
        if (!self->active) {
            return 0;
        }
        Projection projection;
        Mtx camera;
        Mtx transform;
        Mtx rotation;
        f32 saved[7];
        f32 viewport[6];

        Vec position = origin;
        SetCamera(self, camera, projection);
        ClearDisplayLights();
        GXColor ambient = {0, 0, 0, 255};
#ifdef AWL_HOST
        SetAmbientLighting(ambient);
#else
        SetAmbientLighting(&ambient);
#endif
        SetViewport(self, projection, saved, viewport);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        PSMTXScale(transform, self->width, self->width, self->width);
        PSMTXRotRad(rotation, 'x', 0.34906584f);
        PSMTXConcat(rotation, transform, transform);
        PSMTXTransApply(transform, transform, position.x, 0.2f + (position.y - self->height / 2.0f),
                        position.z);
        self->ground->SetMatrix(transform);
        BeginShadowShader(2);
        self->ground->Draw(camera, 0);
        EndShadowShader();
        Restore(saved, viewport);
        GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
        GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_OR, GX_GREATER, 0);
        RestoreTevStageSwaps();
    }
    return 0;
}

} // namespace PreviewDraw
